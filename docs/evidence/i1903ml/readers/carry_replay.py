"""carry_replay.py WORKDIR : every stored Echoing Maul walk of a melee damage dealer under the rule of BotHazard::CarriedMayWait: the walk of the row's yards begins when
it is due in place of at once. Prints what the bearer stood early, the seconds it strikes on, and the spare time that is left."""
import json,statistics as S,sys,collections as C
from table import O
SPEED=7.0;EARLY=1.0;FACTOR=1.15
A=C.defaultdict(list)
for x in O:
    if x['boss']!='Nalorakk' or x['spec'] not in('Arms','Feral','Outlaw','Subtlety'): continue
    for t,k,p,px,py in x['ev']:
        if k!='avoid.hazard' or '"what":"carried"' not in p: continue
        d=json.loads(p)
        if d['spell_id']!=1242869 or d['remaining_ms']<3500: continue
        rem=d['remaining_ms']/1000; y=d['travel_yd']; leave=max(0,rem-EARLY-y*FACTOR/SPEED); A[x['spec']].append((y,rem-y/SPEED,leave,rem-leave-y/SPEED,rem-leave-y*FACTOR/SPEED,rem))
for s,v in A.items():
    print(s,len(v),'walks, yd median',round(S.median(a[0] for a in v),1),'| on the spot before it lands, s: at once',round(S.mean(a[1] for a in v),2),'late',round(S.mean(a[3] for a in v),2),'| strikes on, s: mean',round(S.mean(a[2] for a in v),2),'| walks that leave at once as before',sum(a[2]==0 for a in v),'| least spare s of those that wait, straight',round(min([a[3] for a in v if a[2]>0] or [0]),2))
