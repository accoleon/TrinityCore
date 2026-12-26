"""memberwake.py ARCHIVE: every creature in combat by its own notice (creature_woken how notice) whose nearest enemy was a member other than the tank: who, yards, what fought already, deaths in the 15 s after."""
from common import *
unit={i:(g,n,e) for i,g,n,e in c.execute("select id,guid,name,entry from unit")}
def mem(u):
    g=unit.get(u,('','?',0))[0]
    return MEMBERS.get(int(g.split('-')[-1],16)) if g.startswith('Player') else None
import collections
tot=collections.Counter(); 
for k,(l,run,inst,s,e,*_) in KEYS.items():
    ev=[]
    for cid,u,b,x,y,how,en,yd,nyd in c.execute("select f.id,f.unit,f.begin_ms,f.begin_x,f.begin_y,w.how,w.enemy,w.enemy_yd,w.notice_yd from creature_combat f join creature_woken w on w.combat=f.id where f.run_id=? and f.instance_id=? and f.begin_ms between ? and ? and w.how='notice' order by f.begin_ms",(run,inst,s,e)):
        m=mem(en)
        if m is None or m[3]=='tank':tot['tank' if m else 'pet/other']+=1; continue
        # was the party's tank already fighting? pack engaged before?
        nf=c.execute("select count(*) from creature_combat where run_id=? and instance_id=? and begin_ms<? and coalesce(end_ms,9e18)>?",(run,inst,b,b)).fetchone()[0]
        d=[f"{who(g)} {sec(k,t):.1f}" for t,g,_ in rows(k,'death','died',b,b+15000)]
        tot['member']+=1
        if nf==0: tot['member, nothing fought before']+=1
        print(l,f"{sec(k,b):.1f}",unit[u][1],unit[u][2],'by',SPEC[m[2]],f"{yd:.1f} yd notice {nyd:.1f} at {x:.0f},{y:.0f} fighting already {nf} deaths15s {d}")
print(dict(tot))
