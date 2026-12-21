"""Inspect only addresses on self-created loopback endpoints and a model subnet."""
import socket
from ipaddress import ip_address,ip_network

def classify(text, network):
    addr=ip_address(text)
    if addr.version!=4 or addr.is_unspecified:
        raise ValueError('a specified IPv4 address is required')
    if addr.is_multicast:
        return 'multicast'
    if text=='255.255.255.255' or (network.prefixlen<31 and addr==network.broadcast_address):
        return 'broadcast'
    if network.prefixlen<31 and addr==network.network_address:
        return 'network address'
    return 'unicast'

with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as local:
    local.bind(('127.0.0.1',0))
    addr=local.getsockname()[0]
    assert classify(addr,ip_network('127.0.0.0/8'))=='unicast'
    print('PASS Owned local endpoint',addr,'unicast')
for text,cidr,want in [
    ('192.0.2.1','192.0.2.0/24','unicast'),
    ('192.0.2.255','192.0.2.0/24','broadcast'),
    ('255.255.255.255','192.0.2.0/24','broadcast'),
    ('239.1.2.3','192.0.2.0/24','multicast'),
    ('192.0.2.0','192.0.2.0/24','network address'),
    ('192.0.2.127','192.0.2.0/25','broadcast'),
    ('192.0.2.127','192.0.2.0/24','unicast'),
    ('192.0.2.1','192.0.2.0/31','unicast')]:
    assert classify(text,ip_network(cidr))==want
    print('PASS Model',text,cidr,want)
