"""errand.py DB RUN..: each errand's start and use against its party's first gather: seconds before the party's walk collapse (collapse_begin), and what the gather was doing then"""
import sqlite3,sys,json,collections as C
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
for run in map(int,sys.argv[2:]):
    ch=C.defaultdict(list)
    for t,p in c.execute("select t,payload from event where run_id=? and feature='pull' and type='chain' order by t",(run,)):
        d=json.loads(p)
        if d.get('result') in('begin','collapse_begin','collapsed','ended','end','fight_end','gathered','stand'): ch[d['group']].append((t,d['result'],d.get('chain')))
    n=C.Counter(); w=[]
    for ty in ('errand','use'):
        for t,p in c.execute("select t,payload from event where run_id=? and feature='gate' and type=? order by t",(run,ty)):
            d=json.loads(p)
            if ty=='use' and not d.get('errand'): continue
            s=[x for x in ch[d['group']] if x[0]<=t]; a=[x for x in ch[d['group']] if x[0]>t and x[1]=='collapse_begin']
            n[ty,s[-1][1] if s else 'before any gather']+=1
            if ty=='errand' and a: w.append(round((t-a[0][0])/1000))
    print(run,dict(n),'errand start before the next collapse, s',sorted(w))
