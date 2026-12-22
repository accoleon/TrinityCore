import sqlite3,json,sys,collections
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
R={98008:"SLT",108280:"HTT",97462:"RC"}
P=collections.defaultdict(list)
for t,p in c.execute("select t,payload from event where run_id=? and type='cooldown_plan' order by t",(run,)):
    d=json.loads(p)
    if d.get('driver') in(1234681,1235125,0): P[d['party']].append((t,d))
lost=kept=0; ex=[]
for p,rows in P.items():
    for t in sorted({t for t,d in rows if d.get('what')=='outcome' and d.get('status')=='replanned' and d.get('reason')=='new_window' and 1500<d['eta_ms']<3500}):
        now=[d for tt,d in rows if tt==t]; old=next(d for d in now if d.get('what')=='outcome')
        k=any(d['what'] in('plan',) and d['eta_ms']<5000 for d in now)
        kept+=k; lost+=not k
        ex.append((p,'kept' if k else 'LOST',R.get(old['spell']),'old w %.0f pr %.0f'%(old.get('weight',0)/1e3,old.get('projected',0)/1e3),[(R.get(d.get('spell')),round(d['eta_ms']/1000),round(d.get('weight',0)/1e3),round(d.get('projected',0)/1e3)) for d in now if d['what']!='outcome']))
print(sys.argv[1],run,'kept',kept,'lost',lost)
for e in ex[:int(sys.argv[3])]: print(e)
