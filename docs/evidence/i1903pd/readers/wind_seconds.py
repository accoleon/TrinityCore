"""our keys' seconds without a hit whose cause is the wind, by the pull that followed"""
import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pd/tree/docs/evidence/i1903nt/readers'); sys.dont_write_bytecode=True
import mj,causes,collections as C
T=C.Counter()
for P in mj.load('/tmp/pk',['aa','ab','ac','ad']):
    _,st=causes.run(P,False)
    for a,b,k,why in st:
        w=k.get('wind',0)+k.get('wind gate',0)
        if not w: continue
        nx=next((e[4].get('name') for e in P['ev'] if e[2:4]==('pull','pull') and e[4].get('result')=='pulling' and e[0]>=b-6),'-')
        T[nx]+=w; print(P['s'],'%.0f-%.0f'%(a,b),dict(k),'next',nx,'| last refusal',why)
print(sum(T.values()),T.most_common())
