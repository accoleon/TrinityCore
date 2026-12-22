import sys; exec(open('/tmp/eh_cov.py').read().split("from collections")[0])
from collections import Counter
for run in ('26582959','27596246','22980036','26135323','27700909','22870493','27681167','27351116'):
    r=mc.resolve_ref(run,c); act,ab=r.master(); pl=r.players()
    pid=[p for p,i in pl.items() if i['spec']=='Warrior-Arms'][0]
    b=[(r.fs(e['timestamp']),e['type']) for e in r.events('Buffs','Friendlies',check=False) if e.get('targetID')==pid and e.get('abilityGameID') in(446035,227847)]
    ev=[(r.fs(e['timestamp']),e['abilityGameID']) for e in r.events('Casts','Friendlies',check=False) if e.get('sourceID')==pid and e['type']=='cast']
    bs=[t for t,s in ev if s in(446035,227847)]
    dm=[r.fs(e['timestamp']) for e in (r.events('DamageDone','Friendlies',check=False) or r.events('DamageTaken','Enemies',check=False)) if e.get('sourceID')==pid and e.get('abilityGameID')==50622]
    # windows from cast to last tick within 7 s
    iv=[(x,max([d for d in dm if x<=d<=x+7],default=x)) for x in bs]
    print(run,'buff rows',len(b),b[:4],'durations by ticks',sorted(round(z-x,1) for x,z in iv)[:3],sorted(round(z-x,1) for x,z in iv)[-5:])
    for name,ids in (('Pummel',{6552}),('SpellRefl',{23920}),('DbtS',{118038}),('StormBolt',{107570}),('Shockwave',{46968}),('Rally',{97462}),('Intim',{5246}),('Leap',{6544}),('Cleave',{845}),('Overpower',{7384}),('MS',{12294})):
        ins=[(round(t-x,2),round(z-t,2)) for t,s in ev if s in ids for x,z in iv if x+.05<t<z-.1]
        print('  ',name,sum(1 for t,s in ev if s in ids),'inside',len(ins),ins[:9])
