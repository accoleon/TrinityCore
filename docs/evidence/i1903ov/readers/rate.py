# rate.py <archive> <run> <pkl>: predictors of the next 8 s against what arrived, from the heal_projection rows (look-ahead 2.5 s)
import sqlite3,sys,bisect,math,collections as C,statistics as S
import pickle
from an1 import tank
d=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); rn=int(sys.argv[2]); R=pickle.load(open(sys.argv[3],'rb')); st=dict(d.execute('select id,started_ms from keystone_run where run_id=?',(rn,))); M=C.defaultdict(list)
for r in R:
    for g,p in r['P'].items():
        p['T']=[x[0] for x in p['H']]; p['cum']=[0]
        for x in p['H']: p['cum'].append(p['cum'][-1]+x[7])
        M[g].append((st[r['key'][0]],p))
U={i:l for i,l,gg in d.execute('select id,low,guid from unit') if 'Player' in str(gg)}; A=C.defaultdict(list); f=lambda x:(x or 0)/1000
for g,t,rate,mel,cast,per,la,arr in d.execute('select member,t,rate_loss_pct,melee_pct,cast_pct,periodic_pct,look_ahead_ms,arriving_pct from heal_projection where run_id=?',(rn,)):
    c=[x for x in M.get(U.get(g,-1),[]) if x[0]<t]
    if not c: continue
    s,p=max(c,key=lambda x:x[0]); q=(t-s)/1000
    if not p['maxhp'] or not p['T'] or q>p['T'][-1]-8: continue
    i=bisect.bisect_left(p['T'],q); j=bisect.bisect_left(p['T'],q+8); act=100*(p['cum'][j]-p['cum'][i])/p['maxhp']
    m,c_,pe,r,a=f(mel),f(cast),f(per),f(rate),f(arr); k=8000/la-1; rr=r*(k+1)
    A['tank' if tank(p) else 'other'].append((act,(m+pe)*(k+1)+c_,(m+pe)*(k+1)+c_+a*(k+1),rr,m+pe+c_+r*k,max(m+pe+c_,r)+r*k,m+pe+c_+min(r,m+pe)*k))
N=('timeline, its streams on','the same with arrivals','measured rate alone','timeline then measured rate','the larger, then the rate','timeline then the smaller of rate and streams')
def corr(a,b): ma,mb=S.mean(a),S.mean(b); return sum((x-ma)*(y-mb) for x,y in zip(a,b))/math.sqrt(sum((x-ma)**2 for x in a)*sum((y-mb)**2 for y in b) or 1)
for k,v in A.items():
    print(k,len(v),'rows, arrived in 8 s: mean %.0f%% of health'%S.mean(x[0] for x in v))
    for i,n in enumerate(N,1):
        th=sorted(x[i] for x in v)[int(len(v)*.9)]; w=[x for x in v if x[i]>=th and x[i]>0]
        print(f"  {n:46} mean {S.mean(x[i] for x in v):4.0f} corr {corr([x[0] for x in v],[x[i] for x in v]):.2f} | its heaviest tenth: predicted {S.median(x[i] for x in w):.0f}, arrived {S.median(x[0] for x in w):.0f}, under a quarter {sum(x[0]<.25*x[i] for x in w)/len(w):.0%}")
