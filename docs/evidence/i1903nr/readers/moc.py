"""moc.py: raw Flash of Light of the log (no critical, outside Avenging Wrath) by the target's beacons: a standing one (Elemental, Subtlety), Beacon of the Savior, both, none"""
import pickle,collections as C,statistics as st
L=pickle.load(open('log.pkl','rb')); sp=L['sp']; iv=C.defaultdict(list); op={}; aw=[]
for b in L['Buffs']:
    if b['abilityGameID']==1244893:
        k=sp.get(b['targetID'])
        if b['type']=='applybuff': op[k]=b['t']
        elif b['type']=='removebuff': iv[k].append((op.pop(k,-99),b['t']))
    if b['abilityGameID']==31884 and b['type']=='applybuff': aw.append(b['t'])
T=C.defaultdict(list); n=C.Counter()
for e in L['Healing']:
    if e['type']=='heal' and e['sourceID']==8 and e['abilityGameID']==19750:
        w=sp.get(e['targetID']); s=any(a<=e['t']+.02 and e['t']-.02<=z for a,z in iv[w]); k=('standing' if w in('Elemental','Subtlety') and e['t']<1600 else 'late' if e['t']>=1600 else 'none')+('+savior' if s else ''); n[k]+=1
        if w=='Holy': k+=' self'
        if e['hitType']==1 and not any(a<=e['t']<a+18 for a in aw): T[k].append((e['amount']+e.get('overheal',0)+e.get('absorbed',0))/1e3)
print(dict(n)); print({k:(len(v),round(st.median(v)),[round(x) for x in sorted(v)[::max(1,len(v)//6)]]) for k,v in T.items()})
