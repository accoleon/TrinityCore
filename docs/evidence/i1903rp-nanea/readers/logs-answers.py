#!/usr/bin/env python3
"""The seven logs at Loa Speaker Nanea: her fight's seconds, strikes and half-second waves of Volatile Flames, the most hits of Searing Magma one member
takes in 3 s over the whole run, and the cooldowns the members press in her fight."""
import pickle,collections as C
REFS=('24953478','23320902','24460440','23351536','26582959','26019547','27677950')
MAJOR={31821:'Aura Mastery',108271:'Astral Shift',31224:'Cloak of Shadows',1966:'Feint',5277:'Evasion',118038:'Die by the Sword',97462:'Rallying Cry',642:'Divine Shield',498:'Divine Protection',
 22812:'Barkskin',61336:'Survival Instincts',102558:'Incarnation',633:'Lay on Hands',6940:'Blessing of Sacrifice',1022:'Blessing of Protection',114052:'Ascendance',198838:'Earthen Wall',
 108280:'Healing Tide',98008:'Spirit Link',185311:'Crimson Vial',8004:'Healing Surge',202168:'Impending Victory',192077:'Wind Rush',48707:'Anti-Magic Shell',51052:'Anti-Magic Zone',363534:'Rewind',
 207399:'Ancestral Protection',108281:'Ancestral Guidance',31884:'Avenging Wrath',431416:'Healing Potion',1234768:'Healing Potion',6262:'Healthstone',55342:'Mirror Image',45438:'Ice Block',414658:'Ice Cold',235450:'Prismatic Barrier',235313:'Blazing Barrier',11426:'Ice Barrier'}
for x in REFS:
    d=pickle.load(open(f'/tmp/qe/log-{x}.pkl','rb')); T=d['T']; act=d['act']; pl=d['pl']; fs=lambda e:(e['timestamp']-d['zero'])/1000
    gid=lambda i:(act.get(i) or {}).get('gameID')
    na=[fs(e) for e in T['DamageDone','Friendlies'] if gid(e.get('targetID'))==244889]; a,b=min(na),max(na)
    fl=sorted(fs(e) for e in T['DamageTaken','Friendlies'] if e.get('abilityGameID')==1309931 and e.get('targetID') in pl and a<=fs(e)<=b+1)
    waves=len({int(t*2) for t in fl})
    mg=C.defaultdict(list)
    for e in T['DamageTaken','Friendlies']:
        if e.get('abilityGameID')==1246825 and e.get('targetID') in pl: mg[e['targetID']].append(fs(e))
    best=0; hist=C.Counter()
    for v in mg.values():
        v.sort()
        for i,t in enumerate(v):
            n=sum(t<=u<=t+3 for u in v[i:]); best=max(best,n); hist[n]+=1
    print(x,f'fight {b-a:.0f} s, Flames hits {len(fl)} waves {waves}; Searing Magma hits {sum(map(len,mg.values()))}, most on one member in 3 s {best}, windows {dict(sorted(hist.items()))}')
    cs=[(round(fs(e)-a),pl[e['sourceID']].get('spec','?') if isinstance(pl[e['sourceID']],dict) else pl[e['sourceID']],MAJOR[e['abilityGameID']]) for e in T['Casts','Friendlies'] if e.get('type')=='cast' and e.get('sourceID') in pl and e.get('abilityGameID') in MAJOR and a-2<=fs(e)<=b]
    print('   ',cs)
