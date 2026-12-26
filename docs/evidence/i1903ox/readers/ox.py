"""What the changed rules did, by key: ox.py DB RUN
Members under half their run speed (with the boss alive), the orders that answered it, second soakers, boss pulls that waited for the door, members cut off
by a door or without a path, melee members that kept their place, and Cryo Surge's ticks."""
import json,sqlite3,sys
from collections import Counter
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2])
for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id',(run,)).fetchall():
    M={g:(n,sp) for g,n,sp in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}; suf=next(iter(M.values()))[0][-2:]
    B=[(a,b,n) for a,b,n in c.execute("select begin_ms,end_ms,u.name from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.name in ('The Hoardmonger','Sentinel of Winter','Nalorakk')",(run,i))]
    boss=lambda t:next((n for a,b,n in B if a-1000<=t<=(b or t)),'')
    print(f'== {suf} {rt}'); n=Counter()
    for t,g,ty,p in c.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and t>=? and (type in ('run_slowed','root_order','root_free') or payload like '%touch_stay%' or payload like '%boss_door%' or payload like '%door.cut%' or payload like '%outside_arena%' or type like '%door%' or payload like '%\"second\":true%') order by t",(run,i,s)):
        d=json.loads(p); w=d.get('what',''); T=round((t-s)/1000,1); who=M.get(g,('?',))[0][:7]
        if ty=='run_slowed': print(f"  {T} {who} {w} rate {d['rate']:.2f} {d['slows']} left {d['left_ms']} lasted {d['lasted_ms']} {boss(t)}")
        elif ty=='root_order' and d.get('slowed'): print(f"  {T} {who} answers the slow: {d['name']} -> {d['target']}")
        elif d.get('second') is True: print(f"  {T} {who} second soaker {ty} {d.get('kind')} {d.get('state')} {d.get('reason')}")
        elif w=='touch_stay': n['touch_stay']+=1
        elif 'door' in ty or 'door' in p: n[f"{ty}/{w or d.get('because','')}"[:60]]+=1
        elif 'outside_arena' in p: n['outside_arena '+who]+=1
    print('  ',dict(n))
    q=lambda sql:c.execute(sql,(run,i)).fetchone()[0]
    print('   Cryo Surge ticks',q("select count(*) from damage_taken where run_id=? and instance_id=? and spell=1239871"),'Raging Squall touches',q("select count(*) from damage_taken d join unit u on u.id=d.source where run_id=? and instance_id=? and u.name='Raging Squall'"))
