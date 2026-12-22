"""proof_colossus.py DB: Demolish's strikes after each cast, Colossal Might's grants and Coiled to Spring, per staged bot of the last run."""
import sqlite3,json,sys,collections
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=c.execute("select max(run_id) from run").fetchone()[0]
for n in('Tretrarreise','Tretrarreisf','Tuflashore','Tuflashorf'):
    R=[(t,f,ty,json.loads(p)) for t,f,ty,p in c.execute("select t,feature,type,payload from event e join bot b using(guid) where b.name=? and run_id=? and subsystem='Combat' order by e.id",(n,run))]
    W={440884:1,440886:2,440888:3,436358:0}
    D=collections.defaultdict(list)
    for t,f,ty,p in R:
        if f=='damage' and ty=='done': D[p.get('spell')].append((t,p.get('amount',0),p.get('crit'),p.get('target_guid')))
    print(n,{k:(len(v),round(sum(x[1] for x in v)/len(v))) for k,v in D.items() if k in(440884,440886,440888,12294,845,262115,772,7384,22568,285381,1079)})
    casts=[t for t,f,ty,p in R if f=='rotation' and ty=='cast' and str(p.get('spell')).startswith('436358') or p.get('spell')==436358]
    for t0 in casts[:3]: print('  Demolish',[(round((t-t0)/1000,2),k,a,cr) for k in(440884,440886,440888) for t,a,cr,_ in D[k] if 0<=t-t0<2600])
    au=collections.Counter((p.get('spell') or p.get('aura'),ty) for t,f,ty,p in R if (p.get('spell') or p.get('aura')) in(440989,447513,1270843,1270846,1270840,449538)); print('  auras',dict(au))
