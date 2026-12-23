"""log_sets.py : circles touched by set and specialization in the logs (run in WORKDIR, reads logs.pkl of logs.py)."""
import pickle,math,collections as C,bisect,statistics as S
L=pickle.load(open('logs.pkl','rb'))
PILE={'Bone':(4261.8,-5261.9),'Meat':(4263.7,-5218.5),'Mush':(4217.9,-5235.4)};MID=(4246.5,-5240.9)
def world(q): return None
def samp(P,t):
    i=bisect.bisect_left([q[0] for q in P],t)
    if not P: return None
    i=min(max(i,0),len(P)-1); 
    if i and abs(P[i-1][0]-t)<abs(P[i][0]-t): i-=1
    return P[i][1:3] if abs(P[i][0]-t)<2 else None
tot=C.Counter();secs=C.Counter()
for r in L:
    lo=r['lo'];tk={g for g,s in r['spec'].items() if s in('Blood','Brewmaster','Guardian')}
    ap=[e for e in r.get('Debuffs',[]) if e[4]==1234846 and e[1] in('applydebuff','applydebuffstack','refreshdebuff')]
    ap=[e for i,e in enumerate(ap) if not any(q[3]==e[3] and abs(q[0]-e[0])<.12 for q in ap[:i])]
    sup=[t for t,ty,a,x,y in r['bcast'] if a==1234233 and ty=='cast']
    print('==',r['run'],'supplies',[round(t-lo) for t in sup],'measures',[(round(t-lo),a) for t,ty,a,x,y in r['bcast'] if a in(1235072,1235075,1235076) and ty=='cast'])
    for s in r['spec'].values(): secs[s]+=r['hi']-lo
    for i,t in enumerate(sup):
        e=sup[i+1] if i+1<len(sup) else r['hi']+1
        w=[x for x in ap if t<=x[0]<e]; c=C.Counter(r['spec'][x[3]] for x in w)
        for k,v in c.items(): tot[k]+=v
        print('  set',round(t-lo),dict(c),'times',' '.join(f"{x[0]-t:.1f}{r['spec'][x[3]][:3]}" for x in w))
print({k:(v,'per 100 s',round(100*v/secs[k],2)) for k,v in tot.items()},{k:round(v) for k,v in secs.items()})
