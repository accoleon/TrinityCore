"""before.py DB LABEL SEC0 SEC1 [SPEC|all] [FEATURES to leave out]: rows of a key's members between two seconds."""
import sqlite3,json,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
lab,a,b=sys.argv[2],float(sys.argv[3]),float(sys.argv[4]);sp=sys.argv[5] if len(sys.argv)>5 else 'all';only=sys.argv[6].split(',') if len(sys.argv)>6 else None
R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(R,)).fetchall():
    M={g:(n,x) for g,n,x in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
    if next(iter(M.values()))[0][-2:]!=lab: continue
    for t,g,f,ty,p in c.execute('select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? order by t',(R,i,s+a*1000,s+b*1000)):
        if g not in M or (sp!='all' and str(M[g][1])!=sp): continue
        if only and f not in only and f+'/'+ty not in only: continue
        print(f"{(t-s)/1000:.1f} {M[g][1]} {f}/{ty} {p[:420]}")
    for g in M:
        if sp!='all' and str(M[g][1])!=sp: continue
        print(M[g][1],[(round((t-s)/1000,1),x//100,y//100,sl) for t,x,y,sl in c.execute('select t,x,y,spell from member_sample where run_id=? and guid=? and t between ? and ? order by t',(R,g,s+a*1000,s+b*1000))])
