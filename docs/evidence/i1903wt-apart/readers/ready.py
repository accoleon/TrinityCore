"""ready.py SET...: per death the member's health over the last 8 s, yards to the healer and the tank, Forbearance (25771), and the member's and healer's own answer rows of the last 12 s."""
import sqlite3,sys,json,math,collections as C
for db in sys.argv[1:]:
    c=sqlite3.connect(f'file:{db}/{db}.sqlite?mode=ro',uri=True)
    for kid,ins,s,run in c.execute('select id,instance_id,started_ms,run_id from keystone_run').fetchall():
        M={g:(nm,sp,ro) for g,nm,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(kid,))}
        if not M: continue
        h=next(g for g in M if M[g][2]=='healer');tk=next(g for g in M if M[g][2]=='tank');lab=M[tk][0][-2:]
        for t,g,p in c.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='death' and type='died' order by t",(run,ins)).fetchall():
            if g not in M: continue
            d=json.loads(p);pos=lambda q:c.execute('select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,q,t)).fetchone()
            hp=[round(100*a/b) for a,b in c.execute('select hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,g,t-8000,t))][::2]
            fb=c.execute("select t,what from member_aura where run_id=? and guid=? and spell=25771 and t<=? order by t desc limit 1",(run,g,t)).fetchone()
            k=c.execute("select spell,health_removed,absorbed,max_hp from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?",(run,g,t-500,t+500)).fetchone()
            w=C.Counter()
            for q,f,ty,pp in c.execute("select guid,feature,type,payload from event_row where run_id=? and instance_id=? and guid in (?,?) and t between ? and ?",(run,ins,g,h,t-12000,t)):
                x=json.loads(pp)
                if ty in('defensive','full_heal','external_refused','defensive_hold','consumable','healthstone','personal') or f in('defensive','consumable'): w[(M[q][1],ty,x.get('spell'),x.get('why') or x.get('result') or x.get('what'))]+=1
            print(db,lab,round((t-s)/1000,1),M[g][1],d.get('killer_name'),'by',k and (k[0],round(100*k[1]/k[3])),'hp',hp,'yd healer',round(math.dist(pos(g),pos(h))),'tank',round(math.dist(pos(g),pos(tk))),'Forbearance',fb and (round((fb[0]-t)/1000),fb[1]));print('     ',dict(w))
