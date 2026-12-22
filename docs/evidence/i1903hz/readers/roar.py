"""Frigid Roar 1309919 of the Frigid Maulers (3.5 s cast, half of movement speed and haste a stack, two stacks at most): begun, finished, a party instance."""
import sqlite3,json,os,collections
for st,db,run,sufs in json.loads(os.environ['SETS']):
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); R=collections.defaultdict(lambda:[0,0,[]]); 
    for t,ty,p in c.execute("select t,type,payload from event where run_id=? and feature='timeline' and type in('enemy_cast','enemy_cast_begin') and json_extract(payload,'$.spell')=1309919 order by t",(run,)):
        d=json.loads(p); r=R[d['instance_id']]
        if ty=='enemy_cast_begin': r[0]+=1
        else: r[1]+=1; r[2].append(t)
    b=sum(r[0] for r in R.values()); f=sum(r[1] for r in R.values()); two=sum(1 for r in R.values() for a,z in zip(r[2],r[2][1:]) if z-a<20000)
    print(st,'begun',b,'finished',f,'%.0f%%'%(100*f/max(b,1)),'second one within 20 s of another',two,{k:tuple(v[:2]) for k,v in sorted(R.items())})
