"""gt_end.py: how each Glacial Torment ends in the logs: dispelled by whom, or by the member's own cast (Stoneform, Cloak of Shadows, ...), else run out"""
import collections as C
from lg import load,RUNS
from gt_log import fight
OWN={20594:'Stoneform',31224:'Cloak of Shadows',642:'Divine Shield',45438:'Ice Block',414658:'Ice Cold',48707:'Anti-Magic Shell',265221:'Fireblood',1022:'BoP',204018:'Spellwarding',196718:'Darkness',5277:'Evasion',132411:'Singe Magic',89808:'Singe Magic'}
T=C.Counter(); delay=C.defaultdict(list); races=C.Counter()
for r in RUNS:
    o=load(r); f=fight(o)
    if not f: continue
    a,e=f; ev=o['ev']; ap={}; R={x.get('name'):x.get('race') for x in o['rec']['roster']} if isinstance(o['rec'].get('roster'),list) else {}
    out=[]
    for x in sorted(ev['DebuffsFriendlies'],key=lambda x:x['s']):
        if x['abilityGameID']!=1235549 or not a<=x['s']<=e: continue
        t=x['targetID']
        if x['type']=='applydebuff': ap[t]=x['s']
        elif x['type']=='removedebuff' and t in ap:
            on=ap.pop(t); s=x['s']; why='runs out' if s-on>15.8 else None
            if not why:
                d=[y for y in ev['DispelsFriendlies'] if y.get('extraAbilityGameID')==1235549 and y['targetID']==t and abs(y['s']-s)<.2]
                if d: why='dispel by '+('self' if d[0]['sourceID']==t else 'other')
            if not why:
                c=[y['abilityGameID'] for y in ev['CastsFriendlies'] if y['sourceID']==t and abs(y['s']-s)<.35 and y['type']=='cast']
                why='own '+'/'.join(OWN[q] for q in c if q in OWN) if any(q in OWN for q in c) else 'other %s'%[ (q,(o['ab'].get(q) or {}).get('name') if isinstance(o['ab'].get(q),dict) else o['ab'].get(q)) for q in c][:4]
            if why.startswith('other'): out.append((o['pl'][t]['spec'],round(s-on,1),why))
            else: T[why]+=1; delay[why].append(round(s-on,1))
            if why.startswith('other'): T['other']+=1
    print(r,RUNS[r],[(x.get('race'),x.get('spec')) if isinstance(x,dict) else x for x in (o['rec']['roster'] if isinstance(o['rec']['roster'],list) else [])][:5],out[:6])
print(T); print({k:(sorted(v)[len(v)//2],min(v)) for k,v in delay.items()})
