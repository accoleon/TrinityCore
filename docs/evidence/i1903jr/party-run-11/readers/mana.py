import sys,sqlite3,json,collections as C
db,R=sys.argv[1],int(sys.argv[2]); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot'))
K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
    d=json.loads(p)
    if d['result']=='running' and g in n: K.setdefault(n[g][-2:],(t,d['level'],d['instance_id']))
for s,(t0,lv,ins) in sorted(K.items()):
    if lv!=24: continue
    g=[g for g,x in n.items() if x=='Kukokarn'+s][0]
    for i,a,b,res in c.execute("select id,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and name='The Hoardmonger' and opened_ms>=?",(R,ins,t0)):
        bins=C.defaultdict(list)
        for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?",(R,g,a-3000,b)):
            v=json.loads(p).get('power_before',0)
            if v>1000: bins[max(0,int((t-a)/30000))].append(v)
        print(s,res,'mana(k) per 30 s:',[round(max(bins[k])/1000) if bins[k] else '-' for k in range(int((b-a)/30000)+1)])
