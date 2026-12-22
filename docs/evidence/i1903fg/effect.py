"""Our +24 runs (bots-events archive argv[1]): the grants and heals the changes touch. Runs argv[2], default 4,6,8,9."""
import sqlite3,json,collections,sys,bisect
db=sqlite3.connect('file:%s?mode=ro&immutable=1'%sys.argv[1],uri=True)
RUNS=sys.argv[2] if len(sys.argv)>2 else "4,6,8,9"
W="run_id in("+RUNS+") and guid in(select distinct guid from encounter_player where spec=%d)"
span=db.execute("select sum(b-a)/60000.0 from (select run_id,guid,min(t) a,max(t) b from event where "+W%264+" and type='done' group by run_id,guid)").fetchone()[0]
print('Restoration minutes (first to last heal or hit)',round(span))
A=collections.defaultdict(list);C=collections.defaultdict(list);n=collections.Counter()
for r,g,t,ty,p in db.execute("select run_id,guid,t,type,payload from event where "+W%264+" and type in('aura','cast_verified','healing','done') order by t"):
    p=json.loads(p); s=p.get('spell')
    if ty=='aura' and s==1267089:
        n['override '+p['what']+' at %s'%p['stacks']]+=1
    if ty=='aura' and s==73685: A[r,g].append((t,p['what'],p.get('remove_mode')))
    if ty=='cast_verified': C[r,g].append((t,s)); n['cast %d'%s]+=s in(73685,1064,77472,61295,5394,1267068)
print({k:v for k,v in n.items() if v})
u=collections.Counter(); first=collections.Counter()
for k,L in A.items():
    ap=[t for t,w,m in L if w=='apply']; rm=[t for t,w,m in L if w=='remove']
    for t in ap:
        i=bisect.bisect(rm,t); e=rm[i] if i<len(rm) else t+10000
        c=[s for x,s in C[k] if t+20<x<=e+20 and s in(1064,77472,61295)]
        u['windows']+=1; u['buffed CH/HW']+=sum(s!=61295 for s in c); first[c[0] if c else None]+=1
print(dict(u),'first spender',dict(first))
