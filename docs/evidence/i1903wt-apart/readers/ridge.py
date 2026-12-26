"""ridge.py SET...: the ridge fight of the staged parties of log-22980036 beside the logs: deaths, the Avatar's life, the pack's length and the party's damage a second over it (`pack.py`'s bounds), with p values against the first set."""
import sys,statistics as st,random
from ev import *
from pack import pack
from math import comb
L=[(r,base.log(r)) for r in RUNS];R={}
def rows(X):
    o=[]
    for n,S in X:
        try: lo,hi,P,f,l,ent=pack(S)
        except IndexError: print('no Avatar fight',n);continue
        end=max(x[2] for x in P.values());kill=any(q[0] and q[3]=='killed' and S['unit'].get(q[0],(0,))[0]==241869 for q in S.get('combat',[]))
        dps=sum(r[5] for r in S['dealt'] if lo<=r[0]<=lo+end)/end/1e6;adps=sum(r[5] for r in S['dealt'] if lo<=r[0]<=hi)/(hi-lo)/1e6
        o.append(dict(n=n,lo=lo,life=hi-lo,pack=end,dps=dps,adps=adps,killed=kill,dead=[(round(t,1),S['members'][g][1]) for t,g in S['dead'] if lo-5<=t<=lo+end+3]))
    return o
R['logs']=rows(L)
for d in sys.argv[1:]: R[d]=rows([(d+'-'+S['label'],S) for S in base.keys(d) if 'log-22980036' in S['route'] or 'blood' not in S['route']])
def perm(a,b,n=20000):
    random.seed(1);d=abs(st.mean(a)-st.mean(b));z=a+b;k=0
    for _ in range(n): random.shuffle(z);k+=abs(st.mean(z[:len(a)])-st.mean(z[len(a):]))>=d-1e-12
    return k/n
def show(k,v,ref):
    print('==',k,'fights',len(v),'killed',sum(x['killed'] for x in v),'deaths',sum(len(x['dead']) for x in v),'in',sum(bool(x['dead']) for x in v))
    for q in('life','pack','dps','adps'):
        a=[x[q] for x in v];print('   ',q,'median %.2f mean %.2f p90 %.2f'%(st.median(a),st.mean(a),sorted(a)[int(.9*(len(a)-1))]),'p %.3f'%perm(a,[x[q] for x in ref]) if ref and ref is not v else '')
    for x in v:
        if x['dead']: print('      ',x['n'],x['dead'])
old=[x for d in('ra','rb') if d in R for x in R[d]]
show('logs',R['logs'],None)
if old: show('ra+rb log route',old,None)
for d in sys.argv[1:]:
    if d not in('ra','rb'): show(d,R[d],old)
    if d not in('ra','rb') and old:
        a,n,c,m=sum(len(x['dead']) for x in R[d]),len(R[d]),sum(len(x['dead']) for x in old),len(old);r=n/(n+m);k=a+c
        print('deaths a fight, one-sided binomial p %.3f'%sum(comb(k,i)*r**i*(1-r)**(k-i) for i in range(a+1)))
