"""Small, isolated forwarding model with no operating-system changes."""
from ipaddress import ip_network, ip_address

class Switch:
    def __init__(self, managed):
        self.managed=managed
        self.ports={1:100,2:100,3:100}
        self.learned={}

    def receive(self, port, src, dest):
        self.learned[src]=port
        out=self.learned.get(dest)
        if out is None:
            return set(self.ports)-{port}
        return {out}-{port}

    def speed(self, port, mbps):
        if not self.managed:
            raise PermissionError('unmanaged')
        if mbps not in (10,100) or port not in self.ports:
            raise ValueError('invalid setting')
        self.ports[port]=mbps

def route(dest):
    routes={'192.0.2.0/24':'LAN A','198.51.100.0/24':'LAN B'}
    return next((port for net,port in routes.items() if ip_address(dest) in ip_network(net)), 'no route')

def check(label,actual,want):
    assert actual==want, (label,actual,want)
    print('PASS',label,actual)

hub={1,2,3}
check('Hub repeats from port 1 to',hub-{1},{2,3})
s=Switch(True)
check('Unknown address floods to',s.receive(1,'A','B'),{2,3})
check('Learned return path',s.receive(2,'B','A'),{1})
check('Known destination',s.receive(1,'A','B'),{2})
check('Same-port frame',s.receive(2,'D','B'),set())
s.speed(2,10)
check('Managed port 2 in Mbps',s.ports[2],10)
try:
    Switch(False).speed(2,10)
except PermissionError:
    print('PASS Unmanaged switch rejects a manual change')
else:
    raise AssertionError('unmanaged switch accepted change')
check('Route 198.51.100.22',route('198.51.100.22'),'LAN B')
check('Route 203.0.113.4',route('203.0.113.4'),'no route')
