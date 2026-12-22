import sys,sqlite3,json
db,R=sys.argv[1],int(sys.argv[2]); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot'))
K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
    d=json.loads(p)
    if d['result']=='running' and g in n: K.setdefault(n[g][-2:],(t,d['level'],d['instance_id']))
for s,(t0,lv,ins) in sorted(K.items()):
    if lv!=24: continue
    q=','.join(str(g) for g,x in n.items() if x[-2:]==s)
    for i,a,b,res in c.execute("select id,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and name='The Hoardmonger' and opened_ms>=?",(R,ins,t0)):
        h=c.execute("select max_health,health_end from encounter_target where encounter=? and name='The Hoardmonger'",(i,)).fetchone()
        info=c.execute("select name,role,deaths from encounter_player where encounter=?",(i,)).fetchall()
        deaths=[]
        for t,g,p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and feature='death' and type='died' and t between ? and ?",(R,a,b+3000)):
            x=c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? and payload like '%\"killed\":true%' order by t desc limit 1",(R,g,t-3000,t+1000)).fetchone()
            x=json.loads(x[0]) if x else {}
            deaths.append((n[g][:4],round((t-a)/1000),x.get('spell'),round(100*x.get('damage',0)/x.get('max_hp',1)) if x else None))
        wiped_before=c.execute(f"select count(distinct t/30000) from event where run_id=? and guid in({q}) and feature='wipe' and t between ? and ? and payload like '%detected%'",(R,t0,a)).fetchone()[0]
        casts=[]
        for t,g,p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and feature='rotation' and type='cast_verified' and t between ? and ?",(R,a-5000,b)):
            d=json.loads(p)
            if d.get('spell') in (2825,32182,80353,390386,264667,108280,98008,97462,740,115203,22812,61336,871,118038,31224,1966): casts.append((n[g][:4],d['spell'],round((t-a)/1000)))
        print(s,res,'pull at %.0f s'%((a-t0)/1000),'dur %.0f'%((b-a)/1000),'left %.0f%%'%(100*h[1]/h[0]) if h else '', 'wipes before',wiped_before,'\n   deaths',deaths,'\n   cds',casts)
