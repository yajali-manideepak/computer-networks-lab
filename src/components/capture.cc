// Generate packet traces entirely inside ns-3. No host interfaces are used.
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include <iostream>
#include <vector>
using namespace ns3;

static std::vector<Ptr<Socket>> sockets;
static int requests, replies, greetings;
const std::string request="GET /lab HTTP/1.1\r\nHost: lab.example\r\nConnection: close\r\n\r\n";
const std::string response="HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 3\r\nConnection: close\r\n\r\nOK\n";

class DestinationRule : public ErrorModel {
  public:
    int dropped=0;
  private:
    bool DoCorrupt(Ptr<Packet> packet) override {
        auto copy=packet->Copy();
        PppHeader ppp;
        copy->RemoveHeader(ppp);
        if (ppp.GetProtocol()!=0x0021) return false;
        Ipv4Header ip;
        copy->RemoveHeader(ip);
        if (ip.GetDestination()==Ipv4Address("192.0.2.2")) {
            ++dropped;
            return true;
        }
        return false;
    }
    void DoReset() override { dropped=0; }
};

static void Send(Ptr<Socket> socket,const std::string& data) {
    int n=socket->Send(reinterpret_cast<const uint8_t*>(data.data()),data.size(),0);
    if (n!=static_cast<int>(data.size())) throw std::runtime_error("incomplete write");
}
static std::string Read(Ptr<Packet> p) {
    std::string data(p->GetSize(),'\0');
    p->CopyData(reinterpret_cast<uint8_t*>(data.data()),data.size());
    return data;
}
static void OnRequest(Ptr<Socket> s) {
    while (auto packet=s->Recv()) {
        if (!packet->GetSize()) break;
        if (Read(packet)!=request) throw std::runtime_error("unexpected HTTP request");
        ++requests;
        Send(s,response);
        s->Close();
    }
}
static void AcceptHttp(Ptr<Socket> s,const Address&) {
    sockets.push_back(s);
    s->SetRecvCallback(MakeCallback(&OnRequest));
}
static std::string Greeting() {
    // MySQL protocol-10 greeting fixture. No credentials or login packets.
    std::string data(1,10);
    data+="8.0.0-lab";
    data.push_back(0);
    data.append("\x01\x00\x00\x00",4);
    data+="abcdefgh";
    data.push_back(0);
    data.append("\x01\x82\x21\x02\x00\x08\x00\x15",8);
    data.append(10,0);
    data+="ijklmnopqrst";
    data.push_back(0);
    data+="mysql_native_password";
    data.push_back(0);
    std::string header(4,0);
    header[0]=static_cast<char>(data.size());
    return header+data;
}
static void AcceptDb(Ptr<Socket> s,const Address&) {
    sockets.push_back(s);
    Send(s,Greeting());
    s->Close();
}
static void Receive(Ptr<Socket> s) {
    while (auto packet=s->Recv()) {
        if (!packet->GetSize()) {s->Close();break;}
        auto data=Read(packet);
        if (data==response) ++replies;
        else if (data==Greeting()) ++greetings;
        else throw std::runtime_error("unexpected reply");
    }
}
static void Connected(Ptr<Socket> s) {
    Address remote;
    s->GetPeerName(remote);
    if (InetSocketAddress::ConvertFrom(remote).GetPort()==80) Send(s,request);
}
static void Connect(Ptr<Node> n,uint16_t port) {
    auto client=Socket::CreateSocket(n,TcpSocketFactory::GetTypeId());
    sockets.push_back(client);
    client->SetConnectCallback(MakeCallback(&Connected),MakeNullCallback<void,Ptr<Socket>>());
    client->SetRecvCallback(MakeCallback(&Receive));
    client->Connect(InetSocketAddress(Ipv4Address("192.0.2.2"),port));
}
int main(int argc,char** argv) {
    bool block=argc==2 && std::string(argv[1])=="block";
    GlobalValue::Bind("ChecksumEnabled",BooleanValue(true));
    NodeContainer n;
    n.Create(2);
    PointToPointHelper link;
    link.SetDeviceAttribute("DataRate",StringValue("10Mbps"));
    link.SetChannelAttribute("Delay",StringValue("2ms"));
    auto devices=link.Install(n);
    InternetStackHelper stack;
    stack.Install(n);
    Ipv4AddressHelper addresses;
    addresses.SetBase("192.0.2.0","255.255.255.0");
    addresses.Assign(devices);
    auto rule=CreateObject<DestinationRule>();
    if (block) DynamicCast<PointToPointNetDevice>(devices.Get(1))->SetReceiveErrorModel(rule);
    link.EnablePcap(block?"output/blocked.pcap":"output/allowed.pcap",devices.Get(0),false,true);
    for (uint16_t port : {80,3306}) {
        auto s=Socket::CreateSocket(n.Get(1),TcpSocketFactory::GetTypeId());
        s->Bind(InetSocketAddress(Ipv4Address::GetAny(),port));
        s->Listen();
        s->SetAcceptCallback(MakeNullCallback<bool,Ptr<Socket>,const Address&>(),
                             MakeCallback(port==80 ? &AcceptHttp : &AcceptDb));
        sockets.push_back(s);
    }
    Simulator::Schedule(Seconds(1), &Connect,n.Get(0),80);
    if (!block) Simulator::Schedule(Seconds(2), &Connect,n.Get(0),3306);
    Simulator::Stop(Seconds(6));
    Simulator::Run();
    bool ok=block ? requests==0 && replies==0 && rule->dropped>0 :
                    requests==1 && replies==1 && greetings==1;
    std::cout<<(ok?"PASS ":"FAIL ")<<(block?"DROP 192.0.2.2":"ALLOW")
             <<" HTTP requests="<<requests<<" replies="<<replies
             <<" MySQL sample greetings="<<greetings<<" drops="<<rule->dropped<<'\n';
    sockets.clear();
    Simulator::Destroy();
    return ok ? 0 : 1;
}
