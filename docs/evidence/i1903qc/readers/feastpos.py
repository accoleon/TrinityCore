"""Overlapped pulls begun with a Spirit of Hunger or Effigy fighting (a cast of either in the 12 s before and one after), deaths within 40 s."""
import sys,collections as C;sys.path.insert(0,sys.argv[1]+'/readers')
from mj import load
for d in('no','po'):
    T=C.Counter()
    for P in load(d):
        dead=[e[0] for e in P['ev'] if e[3]=='died']
        ca=[(e[0],e[4]['caster_guid']) for e in P['ev'] if e[3] in('enemy_cast','enemy_cast_begin') and e[4].get('spell') in(1238687,1238801)]
        for e in P['ev']:
            if e[3]=='leftover' and e[4].get('result')=='overlap':
                t=e[0]; pre={g for x,g in ca if t-12<x<=t}; post={g for x,g in ca if t<x<t+30}
                k='alive' if pre&post else 'none'
                T[k,'pulls']+=1; n=sum(t<x<t+40 for x in dead); T[k,'with a death']+=n>0; T[k,'deaths']+=n
    print(d,dict(T))
