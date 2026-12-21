"""An eight-pin continuity model. None represents an open conductor."""
A = 'white-green green white-orange blue white-blue orange white-brown brown'.split()
B = 'white-orange orange white-green blue white-blue green white-brown brown'.split()

def mapping(left, right):
    if len(left) != 8 or len(right) != 8:
        raise ValueError('eight positions required')
    return [right.index(wire)+1 if wire and right.count(wire)==1 else None for wire in left]

def inspect(left, right):
    pins = mapping(left,right)
    if None in pins or len(set(pins)) != 8:
        return 'fault'
    if pins == list(range(1,9)):
        return 'straight'
    if pins == [3,6,1,4,5,2,7,8]:
        return '10/100 crossover'
    return 'miswire'

print('Simulated RJ45 wire map (pin order 1 to 8)')
print('T568A:',', '.join(A))
print('T568B:',', '.join(B))
for label,left,right,want in [
    ('A-A',A,A,'straight'), ('B-B',B,B,'straight'),
    ('A-B',A,B,'10/100 crossover'), ('B-A',B,A,'10/100 crossover'),
    ('open pin 8',A,A[:7]+[None],'fault'),
    ('duplicate',B,B[:7]+[B[0]],'fault'),('reversed',A,A[::-1],'miswire')
]:
    assert inspect(left,right)==want
    print('PASS',label,mapping(left,right),want)
print('A continuity map cannot measure signal quality, split pairs or fiber loss.')
