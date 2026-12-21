"""Synchronous distance-vector rounds, with 16 as RIP infinity."""

def converge(links):
    nodes = ['R1','R2','R3']
    distance = {a:{b:0 if a==b else 16 for b in nodes} for a in nodes}
    for step in range(1,17):
        new = {a:d.copy() for a,d in distance.items()}
        for a,b in links:
            for src,peer in [(a,b),(b,a)]:
                for dst in nodes:
                    new[src][dst] = min(new[src][dst],1+distance[peer][dst],16)
        if new == distance:
            return new
        distance = new
    raise RuntimeError('did not converge')

if __name__ == '__main__':
    chain=[('R1','R2'),('R2','R3')]
    for name,links,want in [('triangle',chain+[('R1','R3')],1),
                            ('direct link down',chain,2),
                            ('isolated R3',chain[:1],16)]:
        table=converge(links)
        assert table['R1']['R3']==table['R3']['R1']==want
        assert all(table[k][k]==0 for k in table)
        print('PASS',name,'R1 to R3 hops:',want if want!=16 else 'unreachable')
        print('  R1 distances:',table['R1'])
