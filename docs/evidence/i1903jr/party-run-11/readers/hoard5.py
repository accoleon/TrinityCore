import sys,sqlite3,json,collections as C
db,R=sys.argv[1],int(sys.argv[2]); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot'))
K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
    d=json.loads(p)
    if d['result']=='running' and g in n: K.setdefault(n[g][-2:],(t,d['level'],d['instance_id']))
T=C.Counter()
for s,(t0,lv,ins) in sorted(K.items()):
    if lv!=24: continue
    mem={g:x[:4] for g,x in n.items() if x[-2:]==s}; q=','.join(map(str,mem))
    for i,a,b,res in c.execute("select id,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and name='The Hoardmonger' and opened_ms>=?",(R,ins,t0)):
        big=C.defaultdict(list)
        for g,t,p in c.execute(f"select guid,t,payload from event where run_id=? and guid in({q}) and feature='damage' and type='taken' and t between ? and ?",(R,a,b)):
            d=json.loads(p)
            if d.get('max_hp') and d['damage']/d['max_hp']>0.40: big[d['spell']].append((mem[g],round((t-a)/1000),round(100*d['damage']/d['max_hp'])))
        print(s,res,dict(big))
