"""arms.py DB RUN.. : Arms and Outlaw against the boss: distance and movement reasons in 5 s steps after each bellow."""
import sqlite3,json,sys,math,collections,statistics as st
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); nm=dict(c.execute("select guid,name from bot"))
gap=collections.defaultdict(collections.Counter); walks=collections.defaultdict(collections.Counter); owner=collections.defaultdict(collections.Counter)
for run in map(int,sys.argv[2:]):
    seen=set()
    for e,o,z in c.execute("select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms",(run,)).fetchall():
        g=[x for x, in c.execute("select guid from encounter_player where encounter=?",(e,))]
        if not g or nm[g[0]][-2:] in seen: continue
        seen.add(nm[g[0]][-2:]); q=",".join(map(str,g))
        b=[]
        for t, in c.execute(f"select t from event where run_id=? and guid in({q}) and t between ? and ? and feature='damage' and type='taken' and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1234681,%') order by t",(run,o,z)):
            if not b or t-b[-1]>15000: b.append(t)
        for x in g:
            n=nm[x][:4]
            if n not in('Tret','Saed'): continue
            dead=c.execute("select min(t) from event where run_id=? and guid=? and type='died' and t>?",(run,x,o+1000)).fetchone()[0] or z
            last=None
            for t,f,ty,p in c.execute("select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? order by t",(run,x,o,min(dead,z))):
                a=[t-k for k in b if k<=t]
                s=int(min(a)//5000*5) if a else -1
                if ty=='cast_verified':
                    if last and t-last>2500:
                        a0=[last-k for k in b if k<=last]; gap[n][int(min(a0)//5000*5) if a0 else -1]+=(t-last-1500)/1000
                    last=t
                if ty in('walk','posture','move','step_back','hazard'):
                    d=json.loads(p); walks[(n,s)][(ty,d.get('what') or d.get('why'),(d.get('spell') or d.get('source') or '')if ty=='hazard' else '')]+=1
for n in gap: print(n,'seconds without a cast by 5 s step after a bellow',{k:round(v) for k,v in sorted(gap[n].items())})
for k in sorted(walks):
    if k[1]>=20 or k[1]==5: print(k,walks[k].most_common(7))
