"""held.py FILE.sqlite: for each death the group cooldowns that `better_later` kept back in the 8 s before it (last reading: loss and usual best of the party), and whether an event row `died` stands beside the killing blow."""
import sqlite3,json,sys,collections as C
c=sqlite3.connect(sys.argv[1]); s0=dict(c.execute('select instance_id,started_ms from keystone_run')); N={51052:'Anti-Magic Zone',97462:'Rallying Cry',31821:'Aura Mastery'}; n=k=0
for t,g,i in c.execute('select t,guid,instance_id from damage_taken where killed=1 order by instance_id,t').fetchall():
    if i not in s0: continue
    h={}
    for x,p in c.execute("select t,payload from event_row where type='reserve' and instance_id=? and t between ? and ? order by t",(i,t-8000,t)):
        j=json.loads(p)
        if j['why']=='better_later': h[N.get(j['spell'],j['spell'])]=f"{(x-t)/1000:.1f} s loss {j['loss_pct']:.0f} usual {j['usual_pct']:.0f} boss in {j['heavy_ms']/1000:.0f}"
    d=c.execute("select count(*) from event_row where type='died' and guid=? and t between ? and ?",(g,t-1500,t+1500)).fetchone()[0]
    n+=1; k+=bool(h); print(i,round((t-s0[i])/1000),'died row' if d else 'no died row',h or 'nothing kept')
print('deaths',n,'with a group cooldown kept in the 8 s before',k)
