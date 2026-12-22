import sys; sys.path.insert(0,'/tmp/gu')
from lib import *
exec(open('/tmp/gu/table.py').read().split("print('source")[0].split("R=pickle")[1].split('\n',1)[1])
O=pickle.load(open('/tmp/gu/dist.pkl','rb')); F=pickle.load(open('/tmp/gu/refs.pkl','rb'))
def show(tag,q):
    ok=[r for r in q if any(r['ser'])]; S=[[a for a in r['ser'] if a] for r in ok]
    if not S: return
    z=[a[0] for s in S for a in s]; A=[arr(r['ser']) for r in ok]; out=[sum(a[0]>8 for a in s) for s in S]
    # after it has once arrived: seconds outside again
    back=[sum(1 for i,a in enumerate(r['ser']) if a and a[0]>8 and i>x) for r,x in zip(ok,A) if x is not None]
    oq=sorted(out); print('%-34s n %3d life %5s | pooled near %3.0f%% median %5s | in after s med %4s p75 %3d never %2d | s out med %4s p75 %3d max %3d | out again %4.1f mean | covered %3.0f%%'%(tag,len(ok),med([r['end']-r['first'] for r in ok]),100*sum(d<=8 for d in z)/len(z),med([100*sum(a[0]<=8 for a in s)/len(s) for s in S]),med([a for a in A if a is not None]),sorted(a if a is not None else 999 for a in A)[3*len(A)//4],sum(a is None for a in A),med(out),oq[3*len(oq)//4],oq[-1],sum(back)/max(1,len(back)),100*len(z)/sum(len(r['ser']) for r in ok)))
for e in NAME:
    show(NAME[e]+' refs',[r for r in F if r['e']==e and r['lv']>20])
    for lv in(20,24):
        for b in(True,False): show(NAME[e]+' ours +%d %s'%(lv,'before' if b else 'after'),[r for r in O if r['e']==e and level(r['p'])==lv and r['before']==b])
