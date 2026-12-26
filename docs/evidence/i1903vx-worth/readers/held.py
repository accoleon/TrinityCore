"""held.py FILE.sqlite [SPELL]: members struck by Pulverize for 30 % and more: health before, what each external and own cooldown did in the 6 s before, what the planner said."""
import sqlite3,sys,json
f=sys.argv[1]; S=int(sys.argv[2]) if len(sys.argv)>2 else 1240280
c=sqlite3.connect(f); K={i:s for i,s in c.execute('select instance_id,started_ms from keystone_run')}; nm=dict(c.execute('select guid,name from keystone_member')); sp=dict(c.execute('select guid,spec from keystone_member')); ro=dict(c.execute('select guid,role from keystone_member')); party={}
for q,i in c.execute('select id,instance_id from keystone_run').fetchall():
    for g, in c.execute('select guid from keystone_member where keystone_run=?',(q,)): party.setdefault(i,[]).append(g)
n=0; dead=0
for t,i,g,hr,ab,bl,hp,m,k in c.execute('select t,instance_id,guid,health_removed,absorbed,blocked,hp,max_hp,killed from damage_taken where spell=? order by t',(S,)).fetchall():
    if i not in K or ro.get(g)=='tank': continue
    p=100*((hr or 0)+(ab or 0)+(bl or 0))/m
    if p<30: continue
    n+=1
    d=[r[0] for r in c.execute('select t from damage_taken where guid=? and killed>0 and t between ? and ?',(g,t,t+6000))]
    tomb=[(round((r[0]-t)/1000,1),r[1],r[2]) for r in c.execute('select t,spell,what from member_aura where guid=? and t between ? and ? and spell in (1235549,1265400,1235641)',(g,t-14000,t+1000))]
    dead+=bool(d); heal=[x for x in party[i] if ro[x]=='healer'][0]
    pos=lambda x:c.execute('select x,y,hp,max_hp from member_sample where guid=? and t<=? order by t desc limit 1',(x,t)).fetchone()
    a,b=pos(g),pos(heal); ds=((a[0]-b[0])**2+(a[1]-b[1])**2)**.5/100 if a and b else -1
    print(f"{i} {(t-K[i])/1000:.1f} {nm[g]} {sp[g]} {p:.0f}% health after {100*(hp or 0)/m:.0f} {'DIES +%.1f'%((d[0]-t)/1000) if d else ''} healer yd {ds:.0f} hp {100*b[2]/b[3]:.0f} tomb {tomb[:4]}")
    for (tt,gg,ty,pl) in c.execute("select t,guid,type,payload from event_row where t between ? and ? and guid in(?,?) and type in('external_wait','external_cast','external_order','external_refused','last_answer','defensive_worth','defensive_hold','cast_verified','external','order') order by t",(t-7000,t+(2500 if d else 500),g,heal)):
        j=json.loads(pl)
        if ty=='external_wait' and j.get('target')!=nm[g]: continue
        if ty in('cast_verified',) and j.get('spell') not in(498,642,633,6940,1022,31821,108271,5277,31224,1966,118038,23920,471195): continue
        if ty in('external_cast','external_refused') or ty!='defensive_hold': print('    ',round((tt-t)/1000,1),nm[gg][:9],ty,{k:v for k,v in j.items() if k in('why','spell','need','projected_pct','cross_in_ms','target','hp_pct','ahead_pct','deadly','result','what','state')})
print(n,'struck',dead,'die within 6 s')
