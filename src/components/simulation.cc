// ns-3.44. One experiment per run. All traffic stays inside the simulator.
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/wifi-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-module.h"
#include <fstream>
#include <iomanip>
using namespace ns3;

static Ptr<PacketSink> sink[2];
static std::ofstream trace;

static void Record(Ptr<Node> receiver) {
    auto p = receiver->GetObject<MobilityModel>();
    trace << Simulator::Now().GetSeconds() << ',' << (p ? p->GetPosition().x : 0)
          << ',' << sink[0]->GetTotalRx() << ',' << sink[1]->GetTotalRx() << '\n';
}

static void InstallFlow(int index, Ptr<Node> from, Ptr<Node> to, Ipv4Address ip) {
    bool tcp = (index == 0);
    const char *type = tcp ? "ns3::TcpSocketFactory" : "ns3::UdpSocketFactory";
    uint16_t port = 5000 + index;
    PacketSinkHelper destination(type, InetSocketAddress(Ipv4Address::GetAny(), port));
    auto receiver = destination.Install(to);
    receiver.Start(Seconds(0));
    sink[index] = DynamicCast<PacketSink>(receiver.Get(0));
    InetSocketAddress remote(ip, port);
    ApplicationContainer sender;
    if (tcp) {
        // Standard FTP-like bulk data model. No protocol login or control traffic.
        BulkSendHelper file(type, remote);
        file.SetAttribute("SendSize", UintegerValue(1024));
        file.SetAttribute("MaxBytes", UintegerValue(0));
        sender = file.Install(from);
    } else {
        OnOffHelper stream(type, remote);
        stream.SetConstantRate(DataRate("640kbps"), 800);
        sender = stream.Install(from);
    }
    sender.Start(Seconds(1));
    sender.Stop(Seconds(11));
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    std::string mode = argv[1];
    if (mode != "dumbbell" && mode != "static" && mode != "mobile") return 2;
    RngSeedManager::SetSeed(42);
    RngSeedManager::SetRun(1);
    Config::SetDefault("ns3::TcpSocket::SegmentSize", UintegerValue(1024));
    NodeContainer nodes;
    nodes.Create(mode == "dumbbell" ? 6 : 4);
    InternetStackHelper stack;
    stack.Install(nodes);
    Ipv4Address target[2];
    Ipv4AddressHelper ip;
    if (mode == "dumbbell") {
        // Nodes 0 and 1 send through 4 -- 5 to nodes 2 and 3.
        auto link = [&](int a,int b,const char *subnet,bool trunk) {
            PointToPointHelper wire;
            wire.SetDeviceAttribute("DataRate", StringValue(trunk ? "2Mbps" : "10Mbps"));
            wire.SetChannelAttribute("Delay", StringValue(trunk ? "10ms" : "2ms"));
            auto device = wire.Install(nodes.Get(a), nodes.Get(b));
            ip.SetBase(subnet,"255.255.255.0");
            return ip.Assign(device);
        };
        link(0,4,"10.1.1.0",false);
        link(1,4,"10.1.2.0",false);
        link(4,5,"10.1.3.0",true);
        target[0]=link(5,2,"10.1.4.0",false).GetAddress(1);
        target[1]=link(5,3,"10.1.5.0",false).GetAddress(1);
        Ipv4GlobalRoutingHelper::PopulateRoutingTables();
    } else {
        MobilityHelper mobility;
        mobility.SetMobilityModel("ns3::ConstantVelocityMobilityModel");
        mobility.Install(nodes);
        for (int i=0; i<4; ++i)
            nodes.Get(i)->GetObject<MobilityModel>()->SetPosition(Vector(i<2 ? 0 : 15, (i%2)*5, 0));
        if (mode == "mobile") {
            auto mobile = nodes.Get(3)->GetObject<ConstantVelocityMobilityModel>();
            mobile->SetVelocity(Vector(6,0,0));
            Simulator::Schedule(Seconds(6),&ConstantVelocityMobilityModel::SetVelocity,mobile,Vector(-6,0,0));
        }
        YansWifiChannelHelper channel;
        channel.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");
        channel.AddPropagationLoss("ns3::RangePropagationLossModel","MaxRange",DoubleValue(35));
        YansWifiPhyHelper phy;
        phy.SetChannel(channel.Create());
        WifiHelper wifi;
        wifi.SetStandard(WIFI_STANDARD_80211a);
        wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager","DataMode",StringValue("OfdmRate6Mbps"),"ControlMode",StringValue("OfdmRate6Mbps"));
        WifiMacHelper mac;
        mac.SetType("ns3::AdhocWifiMac");
        auto devices = wifi.Install(phy,mac,nodes);
        ip.SetBase("10.2.0.0","255.255.255.0");
        auto iface=ip.Assign(devices);
        target[0]=iface.GetAddress(2);
        target[1]=iface.GetAddress(3);
    }
    for (int i=0;i<2;i++) InstallFlow(i,nodes.Get(i),nodes.Get(i+2),target[i]);
    FlowMonitorHelper monitor;
    auto flows=monitor.InstallAll();
    trace.open("output/"+mode+"-trace.csv");
    if (!trace) return 3;
    trace << "seconds,udp_receiver_x_m,tcp_payload_bytes,udp_payload_bytes\n";
    for (int i=0;i<=24;i++)
        Simulator::Schedule(Seconds(i*0.5), &Record, nodes.Get(3));
    Simulator::Stop(Seconds(12.1));
    Simulator::Run();
    trace.close();
    auto classifier=DynamicCast<Ipv4FlowClassifier>(monitor.GetClassifier());
    std::cout<<"scenario,flow,tx_packets,rx_packets,undelivered,delivery_pct,mean_delay_ms,payload_bytes,goodput_mbps\n";
    std::cout<<std::fixed<<std::setprecision(4);
    int seen=0;
    for (const auto& [id,s]: flows->GetFlowStats()) {
        auto fields=classifier->FindFlow(id);
        if (fields.destinationPort!=5000 && fields.destinationPort!=5001) continue;
        int k=fields.destinationPort-5000;
        if (!s.rxPackets || !s.txPackets || !sink[k]->GetTotalRx()) return 4;
        auto bytes=sink[k]->GetTotalRx();
        std::cout<<mode<<','<<(k?"CBR-UDP":"FTP-like-TCP")<<','<<s.txPackets<<','<<s.rxPackets<<','
                 <<s.txPackets-s.rxPackets<<','<<100.0*s.rxPackets/s.txPackets<<','
                 <<s.delaySum.GetMilliSeconds()*1.0/s.rxPackets<<','<<bytes<<','<<bytes*8.0/1e7<<'\n';
        seen++;
    }
    Simulator::Destroy();
    return seen==2 ? 0 : 5;
}
