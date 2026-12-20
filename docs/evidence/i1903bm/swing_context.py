import json,sqlite3,sys,collections
con=sqlite3.connect("file:%s?mode=ro"%sys.argv[1],uri=True)
tot=collections.Counter()
for suf in sys.argv[3:]:
    rows=con.execute("select e.t,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? and b.name=? order by e.t",(int(sys.argv[2]),"Viadok"+suf)).fetchall()
    c0=None; secure=False; walk=False; died=False; posture=None
    for t,f,ty,p in rows:
        d=json.loads(p) if p and p.startswith('{') else {}
        if f=='pull' and ty=='chain' and d.get('chain')==21 and d.get('result')=='begin' and c0 is None: c0=t
        if c0 is None: continue
        if t-c0>90000 or died: break
        if f=='pull' and ty=='secure': secure = d.get('result')=='begin'
        if f=='controller' and '"pull_walk"' in p:
            st=d.get('state'); 
            if st in('fired','accepted'): walk=True
            elif st in('landed','missed','cancelled','refused'): walk=False
        if f=='spacing' and ty=='step_back': tot[(suf,'step')]+=1
        if f=='death' and ty=='died': died=True
        if f=='damage' and ty=='taken' and d.get('spell')==0:
            side='F' if d.get('front',True) else 'B'
            c='secure' if secure else ('walk' if walk else 'stand')
            tot[(c,side,'avoided' if d.get('outcome') in('dodge','parry','miss') else 'landed')]+=1
for k,v in sorted(tot.items()): print(k,v)
