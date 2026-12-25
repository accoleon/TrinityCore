"""The tank's leaps between a gather's begin and its stand, how far off the planned way they land, and what joined the fight off the route within 6 s. python3 leaps.py <archive> <run>"""
import sqlite3,json,collections,sys
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=int(sys.argv[2]); g=collections.Counter(); OFF=(0xbb,0xc9,0xcd,0xce,0xd0)
for i,k,s in c.execute('select instance_id,id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
    n,tk,sp=c.execute("select substr(name,-2),guid,spec from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
    iv=[];a=None
    for t,r in c.execute("select t,json_extract(payload,'$.result') from event_row where run_id=? and instance_id=? and type='chain' and guid=? order by t",(run,i,tk)):
        if r=='begin': a=t
        elif a and r in('gathered','collapsed','stand_clear'): iv.append((a,t)); a=None
    for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and guid=? and type='move_ability' order by t",(run,i,tk)).fetchall():
        d=json.loads(p); nm=d.get('name','?')
        if d.get('result')!='ok': continue
        if not any(x<=t<=y for x,y in iv): g['not gathering: '+nm]+=1; continue
        g['gathering: '+nm+' ('+str(d.get('why'))+')']+=1
        if nm in('Wild Charge','Heroic Leap','Charge') or d.get('why')=='chase':
            j=c.execute("select u.name||' '||u.low,round((begin_ms-?)/1000.,1) from creature_combat q join unit u on u.id=q.unit where q.run_id=? and q.instance_id=? and begin_ms between ? and ?",(t,run,i,t,t+6000)).fetchall()
            print(n,sp,round((t-s)/1000),nm,d.get('why'),round(d.get('walk_yd') or 0),'yd | off the route woken',[x for x in j if int(x[0].split()[-1]) in OFF],'joined',len(j))
for a in sorted(g.items()): print(*a)
