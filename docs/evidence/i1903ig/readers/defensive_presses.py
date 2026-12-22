# every press of the long defensives in the pull until the first death, with whether a planned throw stood within 3 s after it
import json,sqlite3,sys,collections
CD={118038:'DbtS',108271:'AShift',115203:'FortB',22812:'Bark',61336:'SurvI',31224:'Cloak',5277:'Evas'}
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=sys.argv[2]; seen=set(); N=collections.Counter(); secs=0
for e,a,b,res in c.execute("select id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id=3207 order by opened_ms",(run,)).fetchall():
    m=dict(c.execute("select guid,name from encounter_player where encounter=?",(e,)))
    if not m or frozenset(m) in seen: continue
    seen.add(frozenset(m)); q=','.join(map(str,m))
    d=c.execute(f"select min(t) from event where run_id=? and guid in({q}) and type='died' and t between ? and ?",(run,a,b)).fetchone()[0]; end=d or b; secs+=(end-a)/1e3
    P={}
    for t,p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and t between ? and ? and ((feature='rotation' and type in('cast_verified','cast_unverified')) or (feature='cooldown' and type='cast') or (feature='timeline' and type='defensive')) order by t",(run,a,end)):
        s=json.loads(p).get('spell')
        if s in CD:
            l=P.setdefault(CD[s],[]); x=(t-a)/1e3
            if not l or x-l[-1]>5: l.append(x)
    for k,v in P.items():
        for x in v: N[k, 'bellow' if min(abs(x-(8.5+40.2*i)) for i in range(8))<4.5 else 'else']+=1
    print(next(iter(m.values()))[-2:],res,{k:[round(x) for x in v] for k,v in P.items()})
print(round(secs),{f'{k[0]} {k[1]}':round(v/secs*240,2) for k,v in sorted(N.items())},'presses in 240 s')
