"""free.py: each armament of the log that no cast gave (paladin's buff and an ally's within .15 s): who bore the same kind already, distance to the tank"""
import pickle,collections as C,math
L=pickle.load(open('log.pkl','rb')); sp=L['sp']
iv=C.defaultdict(list); op={}
for b in L['Buffs']:
    if b['abilityGameID'] in(432496,432502):
        k=(b['abilityGameID'],sp.get(b['targetID']))
        if b['type']=='applybuff': op[k]=b['t']
        elif b['type']=='removebuff' and k in op: iv[k].append((op.pop(k),b['t']))
def has(s,w,t): return any(a<t-.05<z for a,z in iv[s,w])
pos=C.defaultdict(list)
for n in('Casts','Healing','DamageTaken','DamageDone'):
    for e in L[n]:
        if 'x' in e:
            u=e['sourceID'] if e.get('resourceActor')==1 else e.get('targetID')
            if u in sp: pos[sp[u]].append((e['t'],e['x']/100,e['y']/100))
def at(w,t): return min(pos[w],key=lambda p:abs(p[0]-t))
cs=[(e['t'],{432459:432496,432472:432502}[e['abilityGameID']],sp.get(e['targetID'])) for e in L['Casts'] if e['sourceID']==8 and e['type']=='cast' and e['abilityGameID'] in(432459,432472)]
aw=[b['t'] for b in L['Buffs'] if b['abilityGameID']==31884 and b['type']=='applybuff']
P=[b for b in L['Buffs'] if b['abilityGameID'] in(432496,432502) and b['type'] in('applybuff','refreshbuff')]
T=C.defaultdict(C.Counter)
for b in P:
    if sp.get(b['targetID'])!='Holy': continue
    s,t=b['abilityGameID'],b['t']; c=next((c for c in cs if c[1]==s and abs(c[0]-t)<.15),None)
    if c and c[2]!='Holy': continue
    kind='self-cast' if c else 'forge' if s==432502 and any(abs(t-a)<.3 for a in aw) else 'inspiration'
    o=[sp[x['targetID']] for x in P if x['abilityGameID']==s and x['targetID']!=8 and abs(x['t']-t)<.15]
    d={w:round(math.dist(at('Holy',t)[1:],at(w,t)[1:])) for w in('Blood','Arms','Subtlety','Elemental')}
    T[s,kind][o[0] if o else None]+=1; print(round(t,1),L['ab'][s],kind,o,'bore it already',[w for w in d if has(s,w,t)],d)
print({k:dict(v) for k,v in T.items()})
