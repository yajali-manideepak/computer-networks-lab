# Computer Networks Lab

Fifteen activities cover local networking, routing, TCP applications, packet analysis and network simulation. The [run summary](output/summary.txt) counts local checks. For a single offline report, download the project and open [public/index.html](public/index.html).

| Activity | Method | Recorded evidence |
| --- | --- | --- |
| [01. Copper cable preparation](src/01-cables/) | T568A and T568B wire-map model | [Straight, crossover and fault cases](output/01-cables.txt) |
| [02. Network devices](src/02-devices/) | Hub, learning switch, speed setting and route model | [Forwarding decisions](output/02-devices.txt) |
| [03. NICs and file transfer](src/03-nics/) | ns-3 CSMA, ad hoc Wi-Fi and infrastructure Wi-Fi | [Byte comparisons](output/03-nics.txt) |
| [04. Network commands](src/04-commands/) | Linux loopback and local resolver | [Session log](output/04-commands.txt) |
| [05. Address classification](src/05-addresses/) | Own socket and isolated example subnets | [Classification cases](output/05-addresses.txt) |
| [06. Distance vector](src/06-rip/) | RIP hop counts and simulator configuration | [Routes](output/06-rip.txt) |
| [07. Link state](src/07-ospf/) | Shortest path and OSPF costs | [Paths](output/07-ospf.txt) |
| [08. Java Hello and Echo](src/08-java/) | Client and server over loopback TCP | [Eight checks](output/08-java.txt) |
| [09. HTTP source](src/09-http-source/) | Wireshark display filters | [Request direction](output/09-http-source.txt) |
| [10. HTTP destination](src/10-http-destination/) | Wireshark display filters | [Request and response](output/10-http-destination.txt) |
| [11. Destination blocking](src/11-firewall/) | Simulated destination drop rule | [Before and after](output/11-firewall.txt) |
| [12. HTTP and MySQL](src/12-services/) | HTTP response and MySQL greeting models | [Protocol decoding](output/12-services.txt) |
| [13. Dumbbell](src/13-dumbbell/) | Six nodes with a 2 Mbps bottleneck | [Flows](output/dumbbell.csv) and [trace](output/dumbbell-trace.csv) |
| [14. Static Wi-Fi](src/14-static-wifi/) | Four fixed nodes | [Flows](output/static.csv) and [trace](output/static-trace.csv) |
| [15. Mobile Wi-Fi](src/15-mobile-wifi/) | One receiver moves out of range and returns | [Flows](output/mobile.csv) and [trace](output/mobile-trace.csv) |

## Reproduce the experiments

Tested on Linux x86-64 with Python 3.12, a C++20 compiler, Java 21 and Node.js 24. The Python wheel supplies the ns-3 headers and shared libraries for C++. No Python binding is required. From the repository root run the following commands.

```sh
python3 -m pip install --no-deps --target .deps ns3==3.44.post0
npm ci --ignore-scripts
npm test
```

The suite writes the raw measurements to `output/`. Images and the offline page show the recorded reference run. TCP port numbers can vary. To run Java separately use `java src/08-java/HelloEcho.java`. For separate terminals, start `java src/08-java/HelloEcho.java server 5050` and then run `java src/08-java/HelloEcho.java client 5050`.

## What the results show

- Each of the three simulated NIC setups delivered the entire source file. The receiver compared its contents against the original.
- The isolated TCP server returned the original text, including Telugu, an empty echo and leading spaces. It closed the connection after QUIT.
- Wireshark decoded the simulated GET in frame 4 and the 200 response in frame 6. With the destination drop rule enabled, only the two TCP connection attempts appear in the client trace.
- The static UDP receiver got 999 of 999 packets. The moving receiver got 512. The mobile trace shows a plateau between 3.5 and 8.5 seconds while the receiver was outside the 35 m radio range.

## Routing exercise

![Three-router topology](output/topology.png)

Use three routers with three Gigabit Ethernet interfaces each. Connect each LAN on G0/0. Connect R1 G0/1 to R2 G0/1, R2 G0/2 to R3 G0/1 and R1 G0/2 to R3 G0/2. Use the local router's .1 LAN address as each PC's default gateway. Use [RIPv2](src/06-rip/routers.txt) and [OSPF area 0](src/07-ospf/routers.txt) on separate copies of the topology. Each file has one block per router. The diagram uses OSPF costs. RIP counts hops.

For a Packet Tracer run, inspect the route table and test PC A to PC C. The direct path has fewer hops. The two-link path through R2 costs 20, versus 50 for the direct link. These are predicted paths from the models.

## Interpreting the packet traces

Open [allowed.pcap](output/allowed.pcap) and [blocked.pcap](output/blocked.pcap) in Wireshark. The filters in activities 09–12 are also executed by the Wireshark engine through Wiregasm. The two files contain only ns-3 traffic on a documentation subnet. The simulated block discards packets silently. It does not modify the host firewall. The MySQL sample ends at the server greeting.

## Simulation method and limits

The [shared driver](src/components/simulation.cc) uses seed 42 and run 1. ns-3 BulkSend models FTP-like file data over TCP. UDP sends 800-byte packets at 640 kbps. The sending interval is 1–11 seconds. Sinks continue until the end of the run to drain queues. Goodput divides total received payload bits by the 10-second sending period. The CSV packet counts measure forward IP traffic, including TCP control and retransmissions. Delivery is received divided by transmitted packets. Delay is measured over delivered packets.

Activities 01–03 use models in place of physical cabling, tester readings and hardware setup. Activity 04 is restricted to local traffic and name resolution. Activity 05 uses one owned endpoint plus model addresses. Activities 06–07 include configuration sheets and algorithm tests. A Cisco Packet Tracer project and live router verification are still outstanding. Activities 09–12 use simulated traffic. Live Apache and MySQL services and a host firewall were not used. Local check counts are independent of any college platform grade.
