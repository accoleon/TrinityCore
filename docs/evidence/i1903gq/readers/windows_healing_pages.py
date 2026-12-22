"""heavy windows (survive.py's rule, 7+ creatures) : shield per window by spell, and where the window lies relative to the last vessel use."""
import sys,re; sys.path.insert(0,'/tmp/gq/gl')
from survive import *
KS={25:"27596246",24:"26582959",23:"27681167",22:"27700909",21:"22980036"}
def load(k): return pickle.load(open(f'/tmp/gq/ref-{k}.pkl','rb'))
def rows_ref(k):
    r=ref(KS[k]); d=load(k); uses=[t for t,s,a in d['casts'] if a==1291894]; nm=d['names']
    for w in windows(r):
        g,t=w[0],w[1]
        if len(alive(r,t))<7: continue
        s=collections.Counter()
        for e in d['abs']:
            if e['targetID']==g and t<=e['t']<t+3: s[e['abilityGameID']]+=e['amount']
        yield r,g,t,w,s,uses,nm
def rows_our(n):
    r=ours(n); uses=[e[0] for e in r.d['ev'] if e[2]=='trinket/used' and e[5]['spell']==1291894 and e[5]['result']==0]
    for w in windows(r):
        g,t=w[0],w[1]
        if len(alive(r,t))<7: continue
        s=collections.Counter()
        for e in r.d['ev']:
            if e[2]=='damage/taken' and e[1]==g and t<=e[0]<t+3:
                for a,b in re.findall(r'(\d+):(\d+)',e[5].get('absorbs') or ''): s[int(a)]+=int(b)
        yield r,g,t,w,s,uses,None
def show(lab,R):
    R=list(R); n=len(R)
    if not n: print(lab,0); return R
    sc=[x[4][1307578] for x in R]; since=[min((x[2]-u for u in x[5] if u<=x[2]+3),default=999) for x in R]
    mxhp=st.mean([x[3][3][0][9] for x in R])
    vis=sum(a<=22 for a in since); 
    print(f"{lab:9s} n {n:3d} soulcoil mean {st.mean(sc)/1e3:4.0f}k any {sum(s>0 for s in sc)/n:.0%} mean-if-any {st.mean([s for s in sc if s] or [0])/1e3:.0f}k | in 22 s after a use {vis/n:.0%} | uses {len({min((u for u in x[5] if 0<=x[2]+3-u<=25),default=None) for x in R}-{None})} | all shields {st.mean([sum(x[4].values()) for x in R])/1e3:.0f}k = {st.mean([sum(x[4].values())/x[3][3][0][9] for x in R]):.2f} max hp ({mxhp/1e3:.0f}k)")
    return R
if __name__=='__main__':
    A={}
    for k in KS: A[k]=show(f'log +{k}',rows_ref(k))
    al=show('logs 23-25',A[25]+A[24]+A[23]); al5=show('logs 21-25',sum(A.values(),[]))
    O={n:show(n,rows_our(n)) for n in P24+P20}
    o24=show('ours +24',sum((O[n] for n in P24),[])); o20=show('ours +20',sum((O[n] for n in P20),[]))
    for lab,R in (('logs 23-25',al),('logs 21-25',al5),('ours +24',o24),('ours +20',o20)):
        c=collections.Counter(); m={}
        for x in R:
            c.update(x[4]); m.update(x[6] or {})
        print(lab,[(m.get(k,k),k,round(v/len(R)/1e3,1)) for k,v in c.most_common(14)])
