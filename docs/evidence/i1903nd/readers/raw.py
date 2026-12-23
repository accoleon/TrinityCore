"""raw.py: healing per spell with overheal and critical share, the logged run beside our keys; run in the work directory with p/ and refheal.json."""
import sys,json,collections as C,statistics as st
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nd/tree/docs/evidence/i1903mj/readers')
import mj,keys
H=json.load(open('refheal.json')); NM=json.load(open('/home/accoleon/wowmidnight/stacks/active/i1903nd/tree/docs/evidence/i1903nd/readers/names.json'))
RF=json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903mj/ref.json'))
rf=keys.spans([x[0] for x in RF["done"]]+[x[0] for x in RF["taken"] if x[2]]); S=sum(b-a for a,b in rf)
R=C.defaultdict(list)
for x in H['heal']:
    if x[1]=='Holy': R[x[3]].append((x[4]+x[5],x[4],x[7]==2))
A=C.defaultdict(int)
for x in H['absorb']:
    if x[1]=='Holy': A[x[3]]+=x[4]
O=C.defaultdict(list); T=0
for P in mj.load('p'):
    if P['s'][0]=='c': continue
    o=keys.build(P); T+=sum(b-a for a,b in o['fights']); g=next(k for k,v in P['mem'].items() if v=='Holy')
    for e in P['ev']:
        if e[1]==g and e[2]=='heal' and e[3]=='done': d=e[4]; O[d['spell']].append((d['amount'],d.get('effective') or 0,d['crit']))
def f(v,s):
    if not v: return '%7s %7s %6s %6s %6s %5s'%('-','-','-','-','-','-')
    n=[x[0] for x in v if not x[2]]
    return f"{len(v)/s*60:7.1f} {st.median(n)/1e3 if n else 0:7.1f} {sum(x[0] for x in v)/s/1e3:6.1f} {sum(x[1] for x in v)/s/1e3:6.1f} {100-100*sum(x[1] for x in v)/max(1,sum(x[0] for x in v)):6.0f} {100*sum(x[2] for x in v)/len(v):5.0f}"
print('spell: hits/min, median noncrit raw k, raw k/s, eff k/s, overheal %, crit % | ours')
K=sorted(set(R)|set(O),key=lambda k:-max(sum(x[0] for x in R[k])/S,sum(x[0] for x in O[k])/T))
for k in K[:38]: print(f"{k:8} {NM.get(str(k),'')[:24]:24} {f(R[k],S)} | {f(O[k],T)}")
for n,Q,s in(('ref',R,S),('ours',O,T)): print(n,round(s),'raw',round(sum(x[0] for v in Q.values() for x in v)/s/1e3,1),'eff',round(sum(x[1] for v in Q.values() for x in v)/s/1e3,1))
print('ref absorbs k/s',[(k,NM.get(str(k)),round(v/S/1e3,1)) for k,v in sorted(A.items(),key=lambda x:-x[1])])
