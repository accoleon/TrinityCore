# positions of every member hit by a logged 1242887 of the two resolvable references: yards between the hit members, and from the healer to the boss
import sys,math
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903rc/tree/docs/evidence/i1903qs/readers'); from refs_lib import *
for id in ('26968381','22980036'):
    rf=mc.resolve_ref(id,wc); pl=rf.players(); p=rf.record['pulls'][-1]; a,b=p['fight_start_s'],p['fight_end_s']
    h=[i for i,x in pl.items() if x['spec'].endswith('Holy')][0]; W={}
    last={}
    ev=[e for e in rf.events('DamageTaken',lo_s=a,hi_s=b,extra_ok=True,check=False) if 'x' in e]
    for e in ev:
        t=rf.fs(e['timestamp'])-a
        if e.get('targetID') in pl: last[e['targetID']]=(t,e['x']/100,e['y']/100)
        if e.get('abilityGameID')==1242887 and e['type']=='damage' and e.get('targetID') in pl: W.setdefault(round(t/3),[]).append((round(t,1),e['targetID'],e['x']/100,e['y']/100))
    for w in W.values():
        hh=[z for z in w if z[1]==h]
        print(id,w[0][0],'healer hit' if hh else '-', [(pl[z[1]]['spec'],round(z[2]),round(z[3])) for z in w], 'nearest other to healer yd',round(min([math.dist(hh[0][2:],z[2:]) for z in w if z[1]!=h] or [99])) if hh else '')
