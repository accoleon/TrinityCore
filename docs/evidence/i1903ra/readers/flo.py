import sqlite3,json,collections as C,sys
T='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
MEM={"Kedr":"Bloo","Brae":"Holy","Gelv":"Arms","Goug":"Elem","Teth":"Subt"}
for db in sys.argv[1:]:
    c=sqlite3.connect(f'file:{T}{db}.sqlite?mode=ro',uri=True)
    n=dict(c.execute('select guid,name from bot'))
    for R,b in c.execute('select run_id,build from run').fetchall():
        rows=c.execute("select t,guid,payload,x,y,z from event where run_id=? and feature='damage' and type in('done','taken') and payload like '%244889%'",(R,)).fetchall()
        par=C.defaultdict(list)
        for t,g,p,x,y,z in rows:
            nm=n.get(g,'?')
            if nm[:4] in MEM: par[nm[-2:]].append(t)
        for s,ts in sorted(par.items()):
            # split fights
            ts.sort();fs=[[ts[0],ts[0]]]
            for t in ts:
                if t-fs[-1][1]>20000: fs.append([t,t])
                fs[-1][1]=t
            gs=[g for g,x in n.items() if x[-2:]==s and x[:4] in MEM]
            tank=[g for g in gs if n[g].startswith('Kedr')][0]
            for a,bb in fs:
                if bb-a<10000: continue
                z=C.defaultdict(dict)
                for t,g,zz in c.execute(f"select t,guid,z from event where run_id=? and guid in({','.join(map(str,gs))}) and t between ? and ? and z is not null",(R,a,bb)): z[t//1000][g]=zz
                off=C.Counter();tot=0;mz=[]
                for q in z.values():
                    if tank in q:
                        tot+=1;mz.append(q[tank])
                        for g,v in q.items():
                            if abs(v-q[tank])>6: off[MEM[n[g][:4]]]+=1
                d=[(MEM[n[g][:4]],round((t-a)/1000)) for t,g in c.execute(f"select t,guid from event where run_id=? and feature='death' and type='died' and guid in({','.join(map(str,gs))}) and t between ? and ?",(R,a,bb+5000))]
                print(db,R,b[:9],s,'dur',(bb-a)//1000,'tank z %.0f..%.0f'%(min(mz),max(mz)) if mz else '','secs off floor',dict(off),'of',tot,'deaths',d)
