import sys,math,collections
exec(open(__file__.rsplit('/',1)[0]+'/logs.py').read().split('def log(r)')[0])
x=ref(sys.argv[1]); hi=float(sys.argv[2]); lo=float(sys.argv[3]) if len(sys.argv)>3 else 0; own=x.owner()
from collections import Counter,defaultdict
pl=x.players(); W=defaultdict(Counter); A=defaultdict(Counter); H=defaultdict(Counter); T=defaultdict(lambda: defaultdict(set)); per=Counter()
for e in mpc.ref_damage_events(x,lo,hi):
    s=e.get('sourceID'); s=own.get(s,s) if isinstance(own,dict) else own(s)
    if s not in pl or e.get('targetID') in pl: continue
    a=e.get('amount',0)+e.get('absorbed',0); t=x.fs(e['timestamp']); W[s][int(t//10)]+=a; g=e.get('abilityGameID') or e.get('ability',{}).get('guid'); A[s][g]+=a; H[s][g]+=1
    T[s][int(t)].add((e.get('targetID'),e.get('targetInstance')))
D=mpc.Spells() if hasattr(mpc,'Spells') else None
C=defaultdict(Counter); CT=defaultdict(lambda: defaultdict(list))
for e in x.events('Casts','Friendlies',lo,hi):
    if e.get('type')=='cast' and e['sourceID'] in pl: C[e['sourceID']][e.get('abilityGameID')]+=1; CT[e['sourceID']][e.get('abilityGameID')].append(round(x.fs(e['timestamp'])))
from common import spell
for p in W:
    print('LOG',p,{k:v for k,v in (pl[p] if isinstance(pl[p],dict) else vars(pl[p])).items() if k in('name','spec','role','ilvl','spec_id')}); print('  ',' '.join(f"{W[p][k]/1e7:5.2f}" for k in range(int(hi//10)+1)),f"sum {sum(W[p].values())/1e6:.0f}M")
    print('   dmg',', '.join(f"{spell(g)} {v/1e6:.1f}({H[p][g]})" for g,v in A[p].most_common(14)))
    print('   casts',', '.join(f"{spell(g)} {v}{CT[p][g][:8] if v<=8 else ''}" for g,v in C[p].most_common(26)))
