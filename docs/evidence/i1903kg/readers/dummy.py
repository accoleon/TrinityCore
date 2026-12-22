"""dummy.py DB: the corrections on dummies, the last run: where a Slayer's Strike lands, how the spent buffs end, Killing Spree's strikes"""
import sqlite3,sys,json,collections as C,statistics as st
db=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=db.execute("select max(run_id) from event").fetchone()[0]
bots=dict(db.execute("select guid,name from bot"))
H=C.defaultdict(list); A=C.defaultdict(list); V=C.defaultdict(list)
for t,g,ty,f,p in db.execute("select t,guid,type,feature,payload from event where run_id=? and ((feature='damage' and type='done') or (feature='metrics' and type='aura') or (feature='rotation' and type='cast_verified')) order by t",(run,)):
    d=json.loads(p)
    if f=='damage': H[g].append((t/1000,d))
    elif f=='metrics': A[g].append((t/1000,d))
    else: V[g].append((t/1000,d))
if '-v' in sys.argv:
    g=next(iter(H)); print(H[g][0]); print(A[g][:2]); print(V[g][:2])
def tg(d): return d.get('target_guid')
for g in H:
    n=bots.get(g,'?'); T=C.Counter(d.get('spell') for _,d in H[g])
    if 'Tret' in n:
        single=[(t,tg(d)) for t,d in H[g] if d.get('spell') in(12294,7384,260798) ]
        ss=[(t,tg(d)) for t,d in H[g] if d.get('spell')==445579]; prim=0; k=0
        for t,x in ss:
            b=[y for a,y in single if a<=t]
            if b: k+=1; prim+= x in b[-2:]
        cl=sorted({round(t,1) for t,d in H[g] if d.get('spell')==845})
        for name,sp,by in(('Collateral Damage',334783,{845}),('Opportunist',456120,{7384})):
            u=[t for t,d in H[g] if d.get('spell') in by]
            rm=[t for t,d in A[g] if d.get('spell')==sp and d.get('what')=='remove']; ap=[t for t,d in A[g] if d.get('spell')==sp and d.get('what')!='remove']
            print(n,name,'applied',len(ap),'ended',len(rm),'at its ability',sum(any(-.05<=r-x<=.3 for x in u) for r in rm))
        print(n,'Slayer\'s Strikes',len(ss),'on the primary target',f'{prim}/{k}','Cleaves',len(cl),'Reap',T[446005])
    else:
        ks=sorted(t for t,d in H[g] if d.get('spell')==57841); gr=[]
        for t in ks:
            if gr and t-gr[-1][-1]<.8 and t-gr[-1][0]<4: gr[-1].append(t)
            else: gr.append([t])
        print(n,'Killing Spree main-hand strikes a cast',[len({round(x,2) for x in q}) for q in gr])
