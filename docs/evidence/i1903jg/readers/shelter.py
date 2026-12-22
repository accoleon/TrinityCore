"""shelter.py RUN: of the seconds without a fight in blocks 5 (pulls 18-20) and 6 (20 to Sentinel), how many lie in a hold for Harsh Winds: from a `shelter.leave` hold row of the tank (each holds until the next) or a `seek` phase out of combat to the next `calm`; beside the healer's hold in the same seconds"""
import sys, budget as B, sqlite3, json, collections as C
run=sys.argv[1]; db,r,pk={'7':('run7','5','r7-5'),'8':('run8','6','r8-6')}[run]
B.DB,B.RUN,B.PK=f'{B.W}/{db}.sqlite',r,f'{B.W}/pk/{pk}.pkl'
PS=B.load(); c=sqlite3.connect(f'file:{B.DB}?mode=ro',uri=True); N=dict(c.execute('select guid,name from bot')); K0={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(r,)):
    if json.loads(p)['result']=='running': K0.setdefault(N[g][-2:],t)
for P in PS:
    t0=K0[P['s']]; tank=next(g for g,x in N.items() if x[-2:]==P['s'] and x.startswith('Viad')); H=[]; last=None
    ev=[((t-t0)/1000,ty,json.loads(p)) for t,ty,p in c.execute("select t,type,payload from event where run_id=? and guid=? and feature='shelter' and t>=? order by t,id",(r,tank,t0))]
    o=None; wind=set()
    for t,ty,d in ev:
        if ty=='leave' and d['result']=='hold' or ty=='phase' and d['result']=='seek':
            if o is None: o=t
        elif ty=='phase' and d['result']=='calm' or ty=='leave' and d['result']=='leave':
            if o is not None: H.append((o,t)); o=None
    for a,b in H: wind.update(range(int(a),int(b)+1))
    for i in (5,6):
        n=[s for s in B.rng(P,i) if P['cls'][s]!='fight']; w=[s for s in n if s in wind]; cl=C.Counter(P['cls'][s] for s in w)
        why=C.Counter((d['result'],d.get('why'),d.get('kind')) for t,ty,d in ev if ty=='leave' and B.rng(P,i) and B.rng(P,i)[0]<=t<=B.rng(P,i)[-1])
        if n: print(P['s'],P['lv'],B.BL[i],'no fight',len(n),'of',len(B.rng(P,i)),'| for the wind',len(w),dict(cl),'|',dict(why))
