import sys,sqlite3,json,collections as C
db,R=sys.argv[1],int(sys.argv[2]); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot'))
K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
    d=json.loads(p)
    if d['result']=='running' and g in n: K.setdefault(n[g][-2:],(t,d['level'],d['instance_id']))
for s,(t0,lv,ins) in sorted(K.items()):
    if lv!=24: continue
    mem={g:x[:4] for g,x in n.items() if x[-2:]==s}; q=','.join(map(str,mem))
    for i,a,b,res in c.execute("select id,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and name='The Hoardmonger' and opened_ms>=?",(R,ins,t0)):
        e=a+150000; dmg=0; heal=0; by=C.Counter(); low=[]
        for g,p in c.execute(f"select guid,payload from event where run_id=? and guid in({q}) and feature='damage' and type='taken' and t between ? and ?",(R,a,e)):
            d=json.loads(p); dmg+=d.get('health_removed',0)
        for g,t,p in c.execute(f"select guid,t,payload from event where run_id=? and guid in({q}) and feature='heal' and type='done' and t between ? and ?",(R,a,e)):
            d=json.loads(p); heal+=d.get('effective',0); by[mem[g]]+=d.get('effective',0)
        # members under 40 percent health
        u=C.Counter()
        for g,p in c.execute(f"select guid,payload from event where run_id=? and guid in({q}) and feature='damage' and type='taken' and t between ? and ?",(R,a,e)):
            d=json.loads(p)
            if d.get('max_hp') and d.get('hp',1)/d['max_hp']<0.35: u[mem[g]]+=1
        nothing=C.Counter()
        print(s,res,'first 150 s: taken %.1fM healed %.1fM'%(dmg/1e6,heal/1e6),{k:round(v/1e6,1) for k,v in by.items()},'hits under 35%',dict(u))
