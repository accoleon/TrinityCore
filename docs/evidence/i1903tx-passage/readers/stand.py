"""stand.py ARCHIVE [LIVE]: per key the longest time the tank neither walked 2 yd nor fought, from the key's start to Loa Speaker Nanea's end; the time from the start to the first blow on the causeway; bag gains that fall on no damage or heal of the bearer."""
import sqlite3,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
rn=c.execute('select max(run_id) from keystone_run').fetchone()[0]
ART=(1292299,1292300,1306870,1308012,1308013,1308014); q0=tot=0
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(rn,)).fetchall():
    g=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(k,)).fetchall()); tk=next(x for x in g if g[x].startswith('Morvik'))
    na=c.execute("select cc.begin_ms,cc.end_ms,cc.end_hp from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.entry=244889 and cc.begin_ms>? order by 1",(rn,i,s)).fetchone()
    end=(na and na[1]) or c.execute('select max(t) from member_sample where run_id=? and guid=?',(rn,tk)).fetchone()[0]
    P=c.execute('select t,x,y,flags from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,tk,s,end)).fetchall()
    best=(0,0);a=None
    for t,x,y,f in P:
        if a is None or f&4 or abs(x-a[1])+abs(y-a[2])>200: a=(t,x,y)
        elif t-a[0]>best[0]: best=(t-a[0],a[0]-s)
    r=c.execute(f"select type,payload,t from event_row where run_id=? and guid in ({','.join(map(str,g))}) and feature='passage' and type='result' and t>?",(rn,s)).fetchall()
    el=next((x for x in g if g[x].startswith('Mogrun')),None); quiet=0;n=0
    for (t,) in c.execute(f'select t from member_aura where run_id=? and guid=? and what=0 and spell in {ART} and t>?',(rn,el,s)).fetchall():
        n+=1; quiet+=not any(c.execute(f'select 1 from {tb} where guid=? and t between ? and ? limit 1',(el,t-400,t+100)).fetchone() for tb in('damage_done','heal_done'))
    q0+=quiet;tot+=n
    import json
    print(g[tk][-3:],'now +%d'%((P[-1][0]-s)/1000),'longest stand %.1f s at +%d'%(best[0]/1000,best[1]/1000),'| passages',[(json.loads(p)['before_pull'],json.loads(p)['result'],round((t-s)/1000)) for _,p,t in r],'| Nanea',na and (round((na[0]-s)/1000),na[1] and round((na[1]-na[0])/1000,1)),'| bag',n,'quiet',quiet,'| deaths',c.execute(f"select count(*) from damage_taken where run_id=? and killed=1 and t>? and guid in ({','.join(map(str,g))})",(rn,s)).fetchone()[0])
print('bag gains',tot,'on no damage or heal',q0)
