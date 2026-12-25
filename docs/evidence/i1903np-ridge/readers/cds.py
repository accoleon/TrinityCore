# presses in the ridge's first 70 s: how often each of a spec's 20 most different abilities went, ours beside the log. usage: cds.py DB RUN INST [PLACE 1..3] [SPAN]
import sys,sqlite3,pickle,collections as C
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}; K=pickle.load(open('casts.pkl','rb'))
db,run,inst=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); i=int(sys.argv[4]) if len(sys.argv)>4 else 3; span=float(sys.argv[5]) if len(sys.argv)>5 else 70
d=sqlite3.connect(f"file:{db}?mode=ro",uri=True); route,st=d.execute("select route,started_ms from keystone_run where run_id=? and instance_id=?",(run,inst)).fetchone()
x=ours(d,run,inst,route,st); L=log(route,refs); k=K[logrun(route)]; s,ls=x['b'][i],L['b'][i]
SPEC={'Guardian':104,'Arcane':62,'Subtlety':261,'Restoration':264,'Arms':71,'Holy':65,'Enhancement':263,'Brewmaster':268,'Demonology':266,'Blood':250,'Elemental':262}
for g,n,sp in d.execute("select m.guid,m.name,m.spec from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=?",(run,inst)).fetchall():
    o=C.defaultdict(list); 
    for t,p in d.execute("select t,json_extract(payload,'$.spell') from event_row where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?",(run,g,st+(s-5)*1000,st+(s+span)*1000)): o[p].append(round((t-st)/1000-s))
    ids=[a for a,p in k['pl'].items() if SPEC.get(p[0].split('-')[1])==sp or (sp==257 and p[0]=='Priest-Holy')]
    l=C.defaultdict(list)
    for t,src,a,ty,*_ in k['casts']:
        if src in ids and ty=='cast' and ls-5<=t<ls+span: l[a].append(round(t-ls))
    print('##',n,sp,'casts ours',sum(map(len,o.values())),'log',sum(map(len,l.values())))
    nm=lambda a:k['ab'].get(a,a)
    J=C.defaultdict(lambda:[[],[]])
    for a,v in o.items(): J[nm(a)][0]+=v
    for a,v in l.items(): J[nm(a)][1]+=v
    for a,(p,q) in sorted(J.items(),key=lambda z:-abs(len(z[1][0])-len(z[1][1])))[:26]: print(f"   {a}: ours {sorted(p)[:14]} log {sorted(q)[:14]}")
