import sys,sqlite3,json,math,re,collections
name=sys.argv[1]; d=sqlite3.connect(name+'.sqlite'); RUN=int(sys.argv[2])
K={i:(r,s) for i,r,s in d.execute('select instance_id,route,started_ms from keystone_run where run_id=?',(RUN,))}
SP=dict(d.execute('select guid,spec from keystone_member')); ROLE=dict(d.execute('select guid,role from keystone_member'))
for spells,label in (((1297749,),'TEMPEST OUTSIDE'),((1235641,1235640,1235635),'SQUALL'),((1236289,),'BLIZZARD')):
    R=d.execute("select t,guid,instance_id,spell,health_removed+absorbed,max_hp,killed,x/100.0,y/100.0 from damage_taken where run_id=? and spell in (%s) order by instance_id,guid,t"%','.join(map(str,spells)),(RUN,)).fetchall()
    # clusters
    C=[]
    for r in R:
        if C and C[-1][-1][1:3]==r[1:3] and r[0]-C[-1][-1][0]<4000: C[-1].append(r)
        else: C.append([r])
    print('##',name,label,'clusters',len(C),'hits',len(R),'kills',sum(r[6] for r in R))
    for c in C:
        t,g,i=c[0][:3]; b=d.execute("select c.x/100.0,c.y/100.0,spell from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244100 and t between ? and ? order by abs(t-?) limit 1",(RUN,i,t-3000,t+3000,t)).fetchone()
        O=[(round((x-t)/1000,1),p['spell_name'][:8],p['state'],p['reason'],'side' if p['side'] else '') for x,p in ((x,json.loads(p)) for x,p in d.execute("select t,payload from event_row where run_id=? and guid=? and type='order' and t between ? and ? and payload like '%\"kind\":\"soak\"%'",(RUN,g,t-9000,t+3000))) if p['state']!='accepted']
        au=[a for a, in d.execute("select distinct spell from member_aura where run_id=? and guid=? and t between ? and ? and what=0 and spell in (1235841,1263597,1263590)",(RUN,g,t-8000,t))]
        print(K[i][0],'i%d'%i,'%.1f'%((t-K[i][1])/1000),ROLE[g],SP[g],'ticks',len(c),'%d%%'%(100*sum(x[4] for x in c)/max(1,c[0][5])),'KILLED' if any(x[6] for x in c) else '','yd',b and round(math.hypot(b[0]-c[0][7],b[1]-c[0][8]),1),'auras',au,O[:9])
