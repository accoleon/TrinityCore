exec(open('arms_h.py').read().split("cs=[")[0].replace("A,B=1295,1398","A,B=1301.3,1397.6"))
import pickle,statistics as st
L=B-A; T=C.Counter(); span={}
for t,e in ((r.fs(e['timestamp']),e) for e in r.events('DamageDone','Friendlies',A,B)):
    if e.get('sourceID') in(4,) and e['type']=='damage':
        k=(e['targetID'],e.get('targetInstance')); T[k]+=e['amount']+e.get('absorbed',0); span.setdefault(k,[t-A,t-A])[1]=t-A
print('reference Arms k/s by target',{str(k):(round(v/L/1e3,1),[round(x) for x in span[k]]) for k,v in T.most_common(12)})
F=[(f,p) for f,ps in(('kd3',('ra','rb','rc')),('kd4',('sa','sc')),('kd5',('ta','td'))) for p in ps]; her=[];oth=[]
for f,p in F:
    v=pickle.load(open(f+'.c.pkl','rb'))[p]; l=v['b']-v['a']; h=C.Counter(); refl=0
    for t,m,ft,ty,d,x,y in v['rows']:
        if m=='Tret' and ft=='damage' and ty=='done' and d.get('amount') and 0<=t<=l: h[d.get('target_entry')]+=d['amount']/l/1e3
    her.append(h[244889]); oth.append(sum(h.values())-h[244889]); print(p,{k:round(x,1) for k,x in h.most_common(5)})
sem=lambda x: st.stdev(x)/len(x)**.5
print(f"ours, seven fights: on her {st.mean(her):.1f} +- {sem(her):.1f}, on others {st.mean(oth):.1f}, together {st.mean([a+b for a,b in zip(her,oth)]):.1f} +- {sem([a+b for a,b in zip(her,oth)]):.1f}, worst {min(a+b for a,b in zip(her,oth)):.0f}")
