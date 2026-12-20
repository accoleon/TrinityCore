import json,sqlite3,sys,collections
con=sqlite3.connect("file:%s?mode=ro"%sys.argv[1],uri=True)
for suf in sys.argv[3:]:
    rows=con.execute("select e.t,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? and b.name=? order by e.t",(int(sys.argv[2]),"Viadok"+suf)).fetchall()
    c0=gend=None
    for t,f,ty,p in rows:
        d=json.loads(p) if p and p.startswith('{') else {}
        if f=='pull' and ty=='chain' and d.get('chain')==21:
            if c0 is None and d.get('result')=='begin': c0=t
            elif c0 and gend is None and d.get('result') in ('stop','collapse_begin','gathered','timeout','regroup'): gend=t
        if c0 and gend is None and f=='death' and ty=='died': gend=t
    if not c0: continue
    gend=gend or c0+45000
    src=collections.Counter(); heal=0
    for t,f,ty,p in rows:
        if not c0<=t<gend: continue
        d=json.loads(p) if p and p.startswith('{') else {}
        if f=='damage' and ty=='taken':
            k=('Stagger' if d.get('spell')==124255 else d.get('source','?')[:14]+':'+str(d.get('spell')))
            src[k]+=d.get('health_removed',0)
    tot=sum(src.values())
    print(suf,f"gather {(gend-c0)/1000:.0f}s removed {tot/1e6:.1f}M:",", ".join(f"{k} {v/1e6:.1f}M" for k,v in src.most_common(7)))
