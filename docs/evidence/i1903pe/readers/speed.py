"""speed.py KEY...: the members' yards a second along their walk while a `Party` stand gather is drawn or brought back, from events 1-5 s apart that lie 6 yd or more apart; the tank's beside it."""
import sys,pickle,math,collections as C
for g in (sys.argv[1:] or ["aa","ab","ac","ad"],):
    A=C.defaultdict(list)
    for K in g:
        ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]; on=False; last={}
        for t,m,f,x,y,p in ev:
            if f=="pull.chain" and p["result"]=="begin": on=True; last={}
            if f=="pull.chain" and p["result"]=="stand": on=False
            if not on or not x: continue
            q=last.get(m)
            if q is None: last[m]=(t,x,y); continue
            dt=t-q[0]
            if dt<1: continue
            yd=math.hypot(x-q[1],y-q[2])
            if dt<=5 and yd>=6 : A[m].append(yd/dt)
            last[m]=(t,x,y)
    for m,v in A.items(): v.sort(); print(m,len(v),"10/25/50/75/90 pct yd/s"," ".join(f"{v[int(len(v)*q)]:.1f}" for q in(.1,.25,.5,.75,.9)))
