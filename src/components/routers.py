"""Generate two separate simulator configuration sheets for the same topology."""
from ipaddress import ip_interface
from pathlib import Path

routers={
    'R1':[('192.168.10.1/24',1),('10.0.12.1/30',10),('10.0.13.1/30',50)],
    'R2':[('192.168.20.1/24',1),('10.0.12.2/30',10),('10.0.23.1/30',10)],
    'R3':[('192.168.30.1/24',1),('10.0.23.2/30',10),('10.0.13.2/30',50)]}
links={}
for r,interfaces in routers.items():
    for ip,cost in interfaces:
        a=ip_interface(ip)
        links.setdefault(a.network,[]).append((r,a.ip,cost))
assert len(links)==6
for net,ports in links.items():
    assert len(ports)==(2 if net.prefixlen==30 else 1)
    assert len({ip for _,ip,_ in ports})==len(ports)
    assert len({cost for _,_,cost in ports})==1
print('PASS Three distinct LANs and three matching transit links')
for lab in ['06-rip','07-ospf']:
    ospf=lab=='07-ospf'
    blocks=[]
    for idx,(name,ports) in enumerate(routers.items(),1):
        lines=['! '+name,'enable','configure terminal','hostname '+name]
        for i,(ip,cost) in enumerate(ports):
            addr=ip_interface(ip)
            lines+=['interface GigabitEthernet0/'+str(i),f' ip address {addr.ip} {addr.netmask}']
            if ospf:
                lines+=[' ip ospf cost '+str(cost)]
            lines+=[' no shutdown',' exit']
        if ospf:
            lines+=['router ospf 1',' router-id '+'.'.join([str(idx)]*4)]
            for ip,_ in ports:
                net=ip_interface(ip).network
                lines+=[f' network {net.network_address} {net.hostmask} area 0']
        else:
            lines+=['router rip',' version 2',' no auto-summary',' network 10.0.0.0',
                    ' network '+str(ip_interface(ports[0][0]).network.network_address)]
        lines+=[' passive-interface GigabitEthernet0/0','end','show ip interface brief',
                'show ip route','show ip ospf neighbor' if ospf else 'show ip protocols']
        blocks.append('\n'.join(lines))
    text='\n\n'.join(blocks)+'\n'
    assert text.count(' no shutdown')==9
    assert text.count('router ospf 1' if ospf else 'router rip')==3
    Path('src',lab,'routers.txt').write_text(text)
    print('PASS',lab,'three configuration blocks and nine enabled interfaces')
