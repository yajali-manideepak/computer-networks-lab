"""Local Linux network diagnostics. Read only our own test sockets."""
import fcntl, socket, struct, subprocess
from pathlib import Path

def run(*args):
    print('$',' '.join(args))
    out=subprocess.check_output(args,text=True).strip()
    print(out)
    return out

assert '127.0.0.1' in run('getent','ahostsv4','localhost')
assert 'localhost' in run('getent','hosts','127.0.0.1')
assert '80/tcp' in run('getent','services','http')
print('PASS Local host and service resolution')
with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as route:
    def attr(code):
        reply=fcntl.ioctl(route.fileno(),code,struct.pack('256s',b'lo'))
        return socket.inet_ntoa(reply[20:24])
    address,mask=attr(0x8915),attr(0x891b)
    print('Interface lo:',address,'mask',mask)
    route.connect(('127.0.0.1',9000))
    assert route.getsockname()[0]==address=='127.0.0.1'
    print('PASS The route to localhost uses the loopback source.')
with socket.socket() as server:
    server.bind(('127.0.0.1',0))
    server.listen()
    host,port=server.getsockname()
    with socket.create_connection((host,port),timeout=3) as client:
        connection,_=server.accept()
        with connection:
            client.sendall(b'network lab')
            assert connection.recv(11,socket.MSG_WAITALL)==b'network lab'
            print('PASS TCP transfer to',host,'port',port)
            print('Local connection states for this server only')
            rows=Path('/proc/net/tcp').read_text().splitlines()[1:]
            states=[line.split()[3] for line in rows if line.split()[1]==f'0100007F:{port:04X}']
            if states:
                print(' '.join({'0A':'LISTEN','01':'ESTABLISHED'}.get(x,x) for x in states))
            assert connection.getpeername()==client.getsockname()
            print('PASS Connected endpoints agree')
print('No external route is used. Local name service can use the hosts file without DNS.')
