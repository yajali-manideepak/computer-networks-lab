"""Shortest paths in an area with known, symmetric interface costs."""
from heapq import heappop, heappush

def path(links,source,target):
    graph={r:[] for r in ['R1','R2','R3']}
    for a,b,cost in links:
        graph[a].append((b,cost))
        graph[b].append((a,cost))
    queue=[(0,[source])]
    settled=set()
    while queue:
        cost,route=heappop(queue)
        here=route[-1]
        if here in settled:
            continue
        settled.add(here)
        if here==target:
            return cost,route
        for node,weight in graph[here]:
            if node not in settled:
                heappush(queue,(cost+weight,route+[node]))
    return None,[]

if __name__ == '__main__':
    edges=[('R1','R2',10),('R2','R3',10),('R1','R3',50)]
    for name,links,answer in [
        ('normal',edges,(20,['R1','R2','R3'])),
        ('R2-R3 down',edges[::2],(50,['R1','R3'])),
        ('isolated R3',edges[:1],(None,[]))]:
        cost,route=path(links,'R1','R3')
        assert (cost,route)==answer
        assert path(links,'R3','R1')==(cost,route[::-1])
        print('PASS',name,'|',' -> '.join(route) or 'unreachable','| cost',cost)
