"""refstretch.py FROM TO: the reference's players' casts that are not rotation (rare ones), enemy first contact and death by creature, and the healer's mana"""
import sys,collections as C
from refmat import *
r=ref('26582959'); act,ab=r.master(); pl=r.players(); a,b=float(sys.argv[1]),float(sys.argv[2]); spec={g:i['spec'].split('-')[-1][:6] for g,i in pl.items()}
nm=lambda e: (ab.get(e.get('abilityGameID')) or {}).get('name',e.get('abilityGameID')) if isinstance(ab.get(e.get('abilityGameID')),dict) else ab.get(e.get('abilityGameID'),e.get('abilityGameID'))
L={}
for kind,side in (('DamageDone','Friendlies'),('DamageTaken','Friendlies'),('Casts','Friendlies'),('Debuffs','Enemies')):
    for e in r.events(kind,side,a,b,check=False):
        for w in('source','target'):
            g=e.get(w+'ID')
            if g is None or g in pl or not act.get(g,{}).get('gameID'): continue
            k=(act[g]['gameID'],g,e.get(w+'Instance') or 0); t=r.fs(e['timestamp']); x=L.setdefault(k,[t,t,0,'']); x[1]=max(x[1],t); x[0]=min(x[0],t)
            if x[0]==t: x[3]=f"{kind}:{nm(e)}:{spec.get(e.get('sourceID'),act.get(e.get('sourceID'),{}).get('name'))}"
            if kind=='DamageDone' and w=='target': x[2]+=e.get('amount',0)
D={}
for e in r.events('Deaths','Enemies',a,b,check=False):
    if e['type']=='death': D[(act.get(e['targetID'],{}).get('gameID'),e['targetID'],e.get('targetInstance') or 0)]=r.fs(e['timestamp'])
for k,x in sorted(L.items(),key=lambda z:z[1][0]):
    if x[2]>1e5: print(f"{x[0]:7.1f}-{x[1]:7.1f} dead {D.get(k,0):7.1f} {k} {act[k[1]].get('name')} {x[2]/1e6:.1f}M first {x[3]}")
n=C.defaultdict(list)
for e in r.events('Casts','Friendlies',a,b,check=False):
    if e['type']=='cast' and e.get('sourceID') in pl: n[spec[e['sourceID']],str(nm(e)),e.get('abilityGameID')].append(round(r.fs(e['timestamp']),1))
print('--- casts used four times or fewer')
for k,v in sorted(n.items(),key=lambda z:z[1][0]):
    if len(v)<=4: print(k,v)
