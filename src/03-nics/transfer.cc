// Transfer the same file over three isolated ns-3 networks.
#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/csma-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/wifi-module.h"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace ns3;
std::string sent, received;
Ptr<Socket> client;

void ReadPart(Ptr<const Packet> packet, const Address&) {
    std::string part(packet->GetSize(),'\0');
    packet->CopyData(reinterpret_cast<uint8_t*>(part.data()), part.size());
    received += part;
}
void SendFile(Ptr<Socket> socket) {
    int bytes=socket->Send(reinterpret_cast<const uint8_t*>(sent.data()),sent.size(),0);
    if (bytes!=(int)sent.size()) throw std::runtime_error("short send");
    socket->Close();
}
void Start(Ptr<Node> source, Ipv4Address ip) {
    client=Socket::CreateSocket(source,TcpSocketFactory::GetTypeId());
    client->SetConnectCallback(MakeCallback(&SendFile),MakeNullCallback<void,Ptr<Socket>>());
    client->Connect(InetSocketAddress(ip,5050));
}
void Run(std::string mode) {
    bool ap=(mode=="infrastructure");
    NodeContainer n;
    n.Create(ap ? 3 : 2);
    NetDeviceContainer cards;
    if (mode=="wired") {
        CsmaHelper lan;
        lan.SetChannelAttribute("DataRate", StringValue("100Mbps"));
        lan.SetChannelAttribute("Delay", TimeValue(MicroSeconds(5)));
        cards=lan.Install(n);
    } else {
        MobilityHelper loc;
        loc.SetMobilityModel("ns3::ConstantPositionMobilityModel");
        loc.Install(n);
        for (uint32_t i=0;i<n.GetN();i++)
            n.Get(i)->GetObject<MobilityModel>()->SetPosition(Vector(5*i,0,0));
        auto channel=YansWifiChannelHelper::Default();
        YansWifiPhyHelper phy;
        phy.SetChannel(channel.Create());
        WifiHelper wifi;
        wifi.SetStandard(WIFI_STANDARD_80211a);
        WifiMacHelper mac;
        if (ap) {
            Ssid id("network-lab");
            mac.SetType("ns3::StaWifiMac","Ssid",SsidValue(id),"ActiveProbing",BooleanValue(false));
            cards=wifi.Install(phy,mac,NodeContainer(n.Get(0),n.Get(1)));
            mac.SetType("ns3::ApWifiMac","Ssid",SsidValue(id));
            cards.Add(wifi.Install(phy,mac,n.Get(2)));
        } else {
            mac.SetType("ns3::AdhocWifiMac");
            cards=wifi.Install(phy,mac,n);
        }
    }
    InternetStackHelper stack;
    stack.Install(n);
    Ipv4AddressHelper addr;
    addr.SetBase("192.0.2.0","255.255.255.0");
    auto iface=addr.Assign(cards);
    PacketSinkHelper receiver("ns3::TcpSocketFactory",InetSocketAddress(Ipv4Address::GetAny(),5050));
    auto app=receiver.Install(n.Get(1));
    app.Get(0)->TraceConnectWithoutContext("Rx", MakeCallback(&ReadPart));
    app.Start(Seconds(0));
    received.clear();
    Simulator::Schedule(Seconds(2), &Start, n.Get(0),iface.GetAddress(1));
    Simulator::Stop(Seconds(5));
    Simulator::Run();
    bool match=(!sent.empty() && received==sent);
    std::cout<<(match ? "PASS " : "FAIL ")<<mode<<"  "<<iface.GetAddress(0)<<" -> "<<iface.GetAddress(1)
             <<"  sent="<<sent.size()<<" received="<<received.size()<<" bytes"<<std::endl;
    client=nullptr;
    Simulator::Destroy();
    if (!match) throw std::runtime_error("file comparison failed");
}
int main() {
    std::ifstream input("src/03-nics/transfer.cc",std::ios::binary);
    sent.assign(std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>());
    for (auto mode: {"wired","ad-hoc","infrastructure"}) Run(mode);
}
