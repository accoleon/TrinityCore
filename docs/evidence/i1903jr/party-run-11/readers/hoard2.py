import sys,sqlite3,json,collections as C
db,R=sys.argv[1],int(sys.argv[2]); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot'))
K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
    d=json.loads(p)
    if d['result']=='running' and g in n: K.setdefault(n[g][-2:],(t,d['level'],d['instance_id']))
A=C.defaultdict(lambda:C.defaultdict(float)); 
print('pull | dur | bellow hits, mean % hp | supplies hits, mean % | spores ticks | burst hits, mean % | taken/s (%hp summed) | heal done M/s by Kuko | members hp<50% at bellow')
for s,(t0,lv,ins) in sorted(K.items()):
    if lv!=24: continue
    q=','.join(str(g) for g,x in n.items() if x[-2:]==s)
    for i,a,b,res in c.execute("select id,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and name='The Hoardmonger' and opened_ms>=?",(R,ins,t0)):
        X=C.defaultdict(list); tot=0; low=[]; mh={}
        for g,p in c.execute(f"select guid,payload from event where run_id=? and guid in({q}) and feature='damage' and type='taken' and t between ? and ?",(R,a,b)):
            d=json.loads(p)
            if not d.get('max_hp'): continue
            f=100*d['damage']/d['max_hp']; X[d['spell']].append(f); tot+=100*d['health_removed']/d['max_hp']
            if d['spell']==1235125: low.append(100*d.get('hp',0)/d['max_hp']<50)
            mh.setdefault(n[g][:4],[]).append(d['max_hp'])
        heal=0; hb=C.Counter()
        for p, in c.execute(f"select payload from event where run_id=? and guid in({q}) and feature='heal' and type='done' and t between ? and ?",(R,a,b)):
            d=json.loads(p); v=d.get('effective',d.get('amount',0)); heal+=v
        dur=(b-a)/1000
        m=lambda k: '%d, %.0f'%(len(X[k]),sum(X[k])/len(X[k])) if X[k] else '0'
        print(s,res,'| %.0f |'%dur,m(1235125),'|',m(1234734),'|',m(1234846),'|',m(1245593),'| %.1f | %.0f k |'%(tot/dur,heal/dur/1000),'%d/%d'%(sum(low),len(low)),'| maxhp',{k:round(min(v)/1000) for k,v in mh.items()})
