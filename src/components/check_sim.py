import csv
from pathlib import Path
for scenario in ('dumbbell','static','mobile'):
    def table(suffix):
        with Path('output',scenario+suffix+'.csv').open() as fp:
            return list(csv.DictReader(fp))
    rows,trace=table(''),table('-trace')
    assert len(trace)==25 and len(rows)==2
    assert {r['flow'] for r in rows}=={'FTP-like-TCP','CBR-UDP'}
    for i,line in enumerate(trace):
        assert float(line['seconds'])==i/2
    for row in rows:
        assert row['scenario']==scenario
        tx,rx,lost,size=map(int,(row[k] for k in ('tx_packets','rx_packets','undelivered','payload_bytes')))
        assert tx==rx+lost and 0<rx<=tx
        assert abs(100*rx/tx-float(row['delivery_pct']))<0.0001
        assert abs(size*8/1e7-float(row['goodput_mbps']))<0.0001
        assert float(row['mean_delay_ms'])>0
        udp=row['flow']=='CBR-UDP'
        seq=[int(p['udp_payload_bytes' if udp else 'tcp_payload_bytes']) for p in trace]
        assert seq==sorted(seq) and seq[0]==0 and seq[-1]==size
        if udp:
            assert size==800*rx
            if scenario=='mobile':
                assert len(set(seq[8:17]))==1 and 0<seq[8]<seq[-1] and lost>0
            else:
                assert lost==0
        print('PASS',scenario,row['flow'],f'{rx}/{tx}',row['delivery_pct']+'%',row['goodput_mbps'],'Mbps')
