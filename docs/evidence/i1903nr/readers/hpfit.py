"""hpfit.py: Holy Power of the logged paladin: gain per cast between two paid spenders (their own readings), one generator between them"""
import pickle,collections as C
L=pickle.load(open('log.pkl','rb')); H=8; ab=L['ab']
cs=sorted([e for e in L['Casts'] if e['sourceID']==H and e['type']=='cast'],key=lambda e:e['t'])
B=sorted([b for b in L['Buffs'] if b['abilityGameID']==54149],key=lambda b:b['t'])
def used(t): return any(abs(b['t']-t)<.12 and b['type'].startswith('remove') for b in B)
GEN={20473:'Shock',19750:'Flash',82326:'HolyLight',275773:'Judg',1241413:'HoW',432459:'Arm',432472:'Arm'}
seg=[];cur=C.Counter();last=None
for e in cs:
    r=next((x for x in e.get('classResources',[]) if x['type']==9),None); s=e['abilityGameID']
    if r:
        if last is not None: seg.append((r['amount']-last,r['amount'],dict(cur)))
        last=r['amount']-r.get('cost',0); cur=C.Counter()
    elif s in GEN: cur[GEN[s]+('+' if used(e['t']) else '')]+=1
free=[e for e in cs if e['abilityGameID'] in(415091,85673,85222) and not any(x['type']==9 for x in e.get('classResources',[]))]
print('spenders paid',sum(1 for e in cs if any(x['type']==9 for x in e['classResources'])),'free',C.Counter(ab[e['abilityGameID']] for e in free))
one=C.defaultdict(C.Counter)
for d,a,c in seg:
    if a<5 and sum(c.values())==1: one[next(iter(c))][d]+=1
for k,v in one.items(): print('single generator',k,dict(v))
print('no generator',C.Counter(d for d,a,c in seg if not c))
G=C.Counter()
for e in cs:
    s=e['abilityGameID']
    if s in GEN: G[GEN[s]+('+' if used(e['t']) else '')]+=1
print('casts',dict(G))
pickle.dump(seg,open('seg.pkl','wb'))
