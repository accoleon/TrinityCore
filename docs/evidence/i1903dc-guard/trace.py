# dc_tr.py <db> <key number 1..8> <from s> <to s>: health of every member per second, big hits, heals by the healer, guard/blow orders
import sqlite3,sys,json,collections
db=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
R=db.execute("select max(run_id) from keystone_run").fetchone()[0]
kid,i=db.execute("select id,instance_id from keystone_run where run_id=? order by id",(R,)).fetchall()[int(sys.argv[2])-1]
t0=db.execute("select opened_ms from encounter where run_id=? and instance_id=? and name like '%Hoard%' order by opened_ms",(R,i)).fetchone()[0]
SP={71:"Arms",262:"Ele",261:"Sub",250:"Blood",65:"Holy",268:"Brew",264:"Resto",103:"Feral",260:"Outl",104:"Guard",577:"Havoc",70:"Ret",251:"Frost"}
m={g:SP[s] for g,s in db.execute("select guid,spec from keystone_member where keystone_run=?",(kid,))}
bn=dict(db.execute("select name,guid from bot"))
a=t0+int(float(sys.argv[3])*1000); b=t0+int(float(sys.argv[4])*1000); ev=[]
hp={}
for t,g,h,x in db.execute("select t,guid,hp,max_hp from member_sample where run_id=? and instance_id=? and t between ? and ? order by t",(R,i,a,b)):
    if g in m: hp.setdefault((t-t0)//1000,{})[m[g]]=round(100*h/x) if x else 0
for s,d in hp.items(): ev.append((t0+s*1000,'HP',' '.join(f'{k}{v}' for k,v in d.items())))
for t,g,s,h,ab,l,x,k in db.execute("select t,guid,spell,health_removed,absorbed,hp,max_hp,killed from damage_taken where run_id=? and instance_id=? and t between ? and ?",(R,i,a,b)):
    if g in m and m[g] not in('Guard','Brew','Blood') and (h+ab)*100>=8*x or k: ev.append((t,'DMG',m.get(g),s,f'{100*(h+ab)/x:.0f}% left {100*l/x:.0f}%','KILL' if k else ''))
for t,g,s,tg,e in db.execute("select t,guid,spell,target,effective from heal_done where run_id=? and instance_id=? and t between ? and ? and effective>90000",(R,i,a,b)):
    if m.get(g) in('Resto','Holy'): ev.append((t,'heal',m[g],s,'->',m.get(tg),e//1000))
for t,g,ty,p in db.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and type in('order','blow_heal','died','guard_spent','throw_answer')",(R,i,a,b)):
    d=json.loads(p)
    if ty=='order' and (d['kind'] not in('guard','defensive','external','cooldown','blow') or d['state'] in('issued','accepted')): continue
    ev.append((t,ty,m.get(g) or m.get(bn.get(d.get('bot'))),{k:d.get(k) for k in('kind','state','reason','spell','held','what','short','driver_spell','target') if d.get(k)}))
for e in sorted(ev,key=lambda e:e[0]): print(round((e[0]-t0)/1000,1),*e[1:])
