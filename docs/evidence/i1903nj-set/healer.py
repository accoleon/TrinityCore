"""The healer from the pull that joins a fight to the first death or +60 s: python3 healer.py DB RUN"""
import sqlite3,json,math,collections,sys,bisect
def go(f,run,tag):
    c=sqlite3.connect('file:%s?mode=ro'%f,uri=True)
    for kid,inst,st,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id',(run,)).fetchall():
        M={g:(r,s,n) for g,r,s,n in c.execute('select guid,role,spec,name from keystone_member where keystone_run=?',(kid,))}
        tk=[g for g in M if M[g][0]=='tank'][0]; hl=[g for g in M if 'heal' in M[g][0]][0]
        for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and type='capacity' and payload like '%decide%' order by t",(run,inst)).fetchall():
            d=json.loads(p)
            if d['beside']<7 or t-st>260000: continue
            dead=[(x,g) for x,g in c.execute("select t,guid from event_row where run_id=? and feature='death' and type='died' and instance_id=? and t>? order by t limit 1",(run,inst,t))]
            fd=dead[0][0] if dead else t+999999
            e=min(fd,t+60000); n=(e-t)/1000
            H=c.execute('select t,spell,target,amount,effective,absorbed from heal_done where run_id=? and instance_id=? and guid=? and t between ? and ?',(run,inst,hl,t,e)).fetchall()
            raw=sum(x[3] or 0 for x in H)/n/1e3; eff=sum(x[4] or 0 for x in H)/n/1e3
            oth=c.execute('select sum(effective) from heal_done where run_id=? and instance_id=? and guid!=? and t between ? and ?',(run,inst,hl,t,e)).fetchone()[0] or 0
            tkn=c.execute('select sum(health_removed) from damage_taken where run_id=? and instance_id=? and t between ? and ?',(run,inst,t,e)).fetchone()[0] or 0
            pos=collections.defaultdict(dict)
            for ts,g,x,y,hp,mx,sp in c.execute('select t,guid,x,y,hp,max_hp,spell from member_sample where run_id=? and instance_id=? and t between ? and ?',(run,inst,t,e)): pos[ts//1000].setdefault(g,(x/100,y/100,hp/mx,mx,sp))
            S=[s for s in sorted(pos) if hl in pos[s]]
            hurt=far=cast=mov=idle=0; prev=None; deficit=0
            for s in S:
                h=pos[s][hl]; low=[g for g in pos[s] if g in M and 0<pos[s][g][2]<.8]
                deficit+=sum((1-pos[s][g][2])*pos[s][g][3] for g in pos[s] if g in M)
                if low:
                    hurt+=1
                    if all(math.dist(h[:2],pos[s][g][:2])>40 for g in low): far+=1
                    elif h[4]: cast+=1
                    elif prev and math.dist(prev,h[:2])>2: mov+=1
                    else: idle+=1
                prev=h[:2]
            casts=c.execute("select payload from event_row where run_id=? and guid=? and subsystem is not null and feature='rotation' and type='cast' and t between ? and ?",(run,hl,t,e)).fetchall()
            C=collections.Counter(json.loads(p[0]).get('spell') for p in casts)
            print(f"{tag} {rt[4:]} i{inst} {(t-st)/1000:4.0f} spec {M[hl][1]} n {n:3.0f}s first death {'+%d'%((fd-t)/1000) if dead and fd-t<130000 else '-'} | raw {raw:4.0f} eff {eff:4.0f} others' {oth/n/1e3:4.0f} taken {tkn/n/1e3:4.0f} cap {d['party_heal']/1e3:4.0f} | deficit {deficit/max(1,len(S))/1e6:4.2f}M | hurt {hurt}/{len(S)}s: allfar {far} casting {cast} walking {mov} idle {idle} | casts {sum(C.values())/n*60:.0f}/min {C.most_common(7)}")
go(sys.argv[1],int(sys.argv[2]),sys.argv[3])
