"""compare.py A B: keys without a death, timed, wiped (six deaths and more, or all five within 90 s), with Fisher's exact p, all deaths and without those in seconds LO-HI (argv 3 4) of set A."""
import sys,subprocess,json
from math import comb
def fisher(a,b,c,d):
    n=a+b+c+d; r=a+b; k=a+c; p=lambda x: comb(r,x)*comb(n-r,k-x)/comb(n,k); q=p(a)
    return sum(p(x) for x in range(max(0,k-n+r),min(r,k)+1) if p(x)<=q*(1+1e-9))
code='''
import sys,json
sys.argv=[sys.argv[0],sys.argv[1]]
from common import *
out={}
for k,(l,run,inst,s,e) in KEYS.items():
    d=[(round(sec(k,t),1),SPEC.get(MEMBERS[g][2])) for t,g,_ in rows(k,"death","died")]
    row=c.execute("select result,elapsed_ms from keystone_run where id=?",(k,)).fetchone()
    out[l]=dict(deaths=d,result=row[0],s=(row[1] or 0)/1000)
print(json.dumps(out))'''
R=[]
for a in sys.argv[1:3]: R.append(json.loads(subprocess.run([sys.executable,'-c',code,a],capture_output=True,text=True,cwd=sys.path[0]).stdout))
lo,hi=(float(x) for x in sys.argv[3:5]) if len(sys.argv)>4 else (0,0)
import statistics
def wiped(d):
    t=[x[0] for x in d]; return any(sum(x<=y<=x+90 for y in t)>=5 for x in t)
T=[]
for r in R:
    n=len(r); clean=sum(not v['deaths'] for v in r.values()); timed=sum(v['result']=='in_time' for v in r.values()); w=sum(wiped(v['deaths']) for v in r.values()); d=sum(len(v['deaths']) for v in r.values())
    cx=sum(not [x for x in v['deaths'] if not lo<=x[0]<=hi] for v in r.values()); T.append((n,clean,timed,w,cx)); f=[v['s'] for v in r.values() if v['s'] and v['result']!='abandoned']
    print(f"keys {n} | without a death {clean} | timed {timed} | wiped {w} | deaths {d} | without a death outside {lo:.0f}-{hi:.0f} s {cx} | median finished {statistics.median(f) if f else 0:.0f} s of {len(f)}")
for i,name in ((1,'without a death'),(2,'timed'),(3,'wiped'),(4,'without a death outside the span')):
    print(name,'p',round(fisher(T[0][i],T[0][0]-T[0][i],T[1][i],T[1][0]-T[1][i]),3))
