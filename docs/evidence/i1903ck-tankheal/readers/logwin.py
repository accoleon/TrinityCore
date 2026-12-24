import sys; sys.path.insert(0,'/tmp/ck/r')
from common import load; m=load()
from collections import Counter
wc=m.WclCache(m.runtime_root()/'cache'/'warcraftlogs'); r=m.resolve_ref('26968381',wc); sp=m.Spells(r.master()[1])
for s in('DeathKnight-Blood','Paladin-Holy'):
    a=[k for k,v in r.players().items() if v['spec']==s][0]
    for g,st in((1,35),(2,132)): print(s,'g',g,{w:round(sum(d[2] for d in m.ref_player_damage(r,st,st+w)[a])/1e6,1) for w in(30,75)})
    print(' first 300 s M',round(sum(d[2] for d in m.ref_player_damage(r,0,300)[a])/1e6,1),Counter(sp.name(x) for t,x,*_ in m.ref_player_casts(r,0,300)[a]).most_common(16))
