"""refheart.py FROM TO: the reference's interrupts and stops by caster spell, its tank's walk every 4 s, and its healer's mana at the pulls"""
import sys,collections as C
from refmat import *
r=ref('26582959'); act,ab=r.master(); pl=r.players(); a,b=float(sys.argv[1]),float(sys.argv[2]); spec={g:i['spec'].split('-')[-1][:6] for g,i in pl.items()}
n=lambda g:spec.get(g) or act.get(g,{}).get('name','?'); nm=lambda s:(ab.get(s) or {}).get('name',s) if isinstance(ab.get(s),dict) else ab.get(s,s)
K=C.Counter(); B=C.Counter(); D=C.Counter()
for e in r.events('Interrupts','Friendlies',a,b,check=False):
    if e['type']=='interrupt': K[n(e['targetID']),nm(e.get('extraAbilityGameID')),n(e['sourceID'])+':'+str(nm(e['abilityGameID']))]+=1
for e in r.events('Casts','Enemies',a,b,check=False):
    if e['type']=='begincast': B[n(e['sourceID']),nm(e['abilityGameID'])]+=1
    if e['type']=='cast': D[n(e['sourceID']),nm(e['abilityGameID'])]+=1
print('begun / done'); [print(' ',k,v,D[k]) for k,v in B.most_common(20)]
print('interrupts'); [print(' ',k,v) for k,v in K.most_common(30)]
last=-9
for kind in ('Casts',):
    for e in r.events(kind,'Friendlies',a,b,check=False):
        if e.get('x') is None or spec.get(e.get('sourceID'))!='Brewma': continue
        t=r.fs(e['timestamp'])
        if t-last>4: last=t; print(f"  tank {t:.0f} ({e['y']/100:.0f},{-e['x']/100:.0f})",end='')
