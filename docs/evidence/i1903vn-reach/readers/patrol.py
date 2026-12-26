"""patrol.py ARCHIVE [SPAWN]: the second the patrol SPAWN joined the party's fight before second 300 (`pull.engaged`), its victim, deaths up to second 230, and the members' damage taken from 100 to 160 s."""
from common import *
sp=int(sys.argv[2]) if len(sys.argv)>2 else 11000565
n=0
for k,(l,run,inst,s,e) in KEYS.items():
    r=[(round(sec(k,t)),p.get('victim')) for t,_,p in rows(k,'pull','engaged',s,s+300000) if p.get('spawn_id')==sp]
    d=[f"{MEMBERS[g][1][:3]}@{sec(k,t):.0f}" for t,g,_ in rows(k,'death','died',s,s+230000)]
    q=c.execute(f"select sum(health_removed) from damage_taken where run_id=? and t between ? and ? and guid in ({','.join(map(str,guids(k)))})",(run,s+100000,s+160000)).fetchone()[0]
    n+=bool(r); print(l,'joined',r,'deaths',d,f"taken 100-160 s {(q or 0)/1e6:.1f} M")
print('joined in',n,'of',len(KEYS))
