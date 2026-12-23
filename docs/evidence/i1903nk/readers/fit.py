"""fit.py DB START_MS SECONDS: which count of the 5 s before a Death Strike explains its heal, in the strikes well over the minimum: heal / maximum health against lost, lost + absorbed, and lost + absorbed
less the own Blood Shield 77535 (correlation, median ratio of heal to each). Then Beacon of the Savior's shield 1245369: what one shield absorbed until the next was put on (8 s or a move)."""
import sqlite3,json,sys,collections as C,statistics as st
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); a=int(sys.argv[2]); b=a+int(sys.argv[3])*1000; n=dict(c.execute("select guid,name from bot")); T=C.defaultdict(list); H=C.defaultdict(list); A=C.defaultdict(float); N=0; ex=C.Counter()
for g,t,k,p in c.execute("select guid,t,feature||'.'||type,payload from event where t between ? and ? and feature in('damage','heal') order by t,id",(a,b)):
    d=json.loads(p)
    if k=='damage.taken':
        s={int(x.split(':')[0]):int(x.split(':')[1]) for x in d.get('absorbs','').replace(',',' ').split()} if d.get('absorbs') else {}
        T[g].append((t,d['damage'],d['absorbed'],s.get(77535,0)));
        for i,v in s.items(): ex[n[g][:6],i]+=v
        if 1245369 in s: A[g,(t-a)//8000]+=s[1245369]
    if k=='heal.done' and d['spell']==45470: H[g].append((t,d['amount']))
for g,v in sorted(H.items()):
    R=[]
    for t,x in v:
        w=[y for y in T[g] if t-5000<=y[0]<=t]; R.append((x,sum(y[1] for y in w),sum(y[1]+y[2] for y in w),sum(y[1]+y[2]-y[3] for y in w)))
    low=min(x[0] for x in R); up=[x for x in R if x[0]>1.3*low and min(x[1:])>0]; print(n[g],'strikes',len(R),'over the minimum',len(up),'minimum %.0fk median %.0fk'%(low/1e3,st.median(x[0] for x in R)/1e3))
    if len(up)>4:
        for i,q in ((1,'lost'),(2,'lost + absorbed'),(3,'less own shield')):
            r=[x[0]/x[i] for x in up]; print('   %-16s heal/count median %.3f, spread (IQR/median) %.2f, correlation %.2f'%(q,st.median(r),(st.quantiles(r,n=4)[2]-st.quantiles(r,n=4)[0])/st.median(r),st.correlation([x[0] for x in up],[x[i] for x in up])))
print('absorbs by spell',{k:round(v/1e3) for k,v in ex.most_common(16)})
if A: v=sorted(A.values()); print('Beacon of the Savior: 8 s spans with an absorb',len(v),'median %.1fk, 90th %.1fk'%(st.median(v)/1e3,v[int(.9*len(v))]/1e3))
