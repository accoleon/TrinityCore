"""fitnew.py: the rows measured again and the death rates fitted on the two sets of the present parties, each set fitted alone and tried on the other; the base beside it."""
import collections as C, math, sys, replay as R
base,tree=R.libs(); R.rows(True)
J=[f for f in R.F if f['src'] in('nb','mj') and R.judged(f)]
for f in J: f['deaths']=[d for d in f['deaths'] if 0<=d[0]<=f['o']['fight_s']+1]
OLDR=dict(R.SEED)
def ratio(sp,which):
    lo=ro=lt=rt=traw=0
    for f in J:
        if f['spec']!=sp: continue
        n=int(min([d[0] for d in f['deaths']]+[f['o']['fight_s']])); k=R.mult(f['level'])/R.mult(24); draw=f['d']['proj_draw_s']
        for a,b,e,_,_ in f['life'].values():
            if e in which:
                s=max(0,min(n,b)-max(0,a)); ro+=which[e][1]*k*s; rt+=which[e][0]*k*(s-(.65*max(0,min(draw,n,b)-max(0,a)) if not f['d']['beside'] else 0))
        lo+=sum(f['o_lost'][:n]); lt+=sum(f['t_lost'][:n]); traw+=sum(f['t_raw'][:n])
    return lo/ro,lt/rt,traw/rt
NEWR=dict(OLDR); NEWR[241816]=(OLDR[241816][0],55000); NEWR[245752]=(OLDR[245752][0],55000)
for sp in('Blood','Brewmaster'): print(sp,'others lost over rows: old %.2f, new %.2f; tank lost %.2f raw %.2f'%(ratio(sp,OLDR)[0],*ratio(sp,NEWR)))
REACH={sp:ratio(sp,NEWR)[0] for sp in('Blood','Brewmaster')}
_t=R.targets
def exps(f,new):
    R.SEED.clear(); R.SEED.update(NEWR if new else OLDR); keep=f['d']
    if new: f['d']=dict(keep,other_reach=REACH[f['spec']])
    if not new and f['src']=='mj': pass
    base.cut_at.argtypes=[R.D]; base.cut_at(f['o']['fight_s'] if f['o']['outcome']=='overlapped' else 1e9)
    if new:
        s=f['src']; f['src']='nb'; o=None
        try: o=R.project(base,f)[1]
        finally: f['src']=s
    else: o=R.project(base,f)[1]
    base.cut_at(1e9); f['d']=keep; return min(o[0],1e3)/1.6,min(o[1],1e3)/14.0,o[2]
Xo=[exps(f,False) for f in J]; Xn=[exps(f,True) for f in J]; R.SEED.clear(); R.SEED.update(OLDR)
def ll(X,Y,kt,ko):
    s=0
    for (t,o,_),f in zip(X,Y):
        a,b=kt*t,ko*o; d=f['deaths']; s+=-(a+b) if not d else math.log(max(1e-12,1-math.exp(-a-b)))+math.log(max(1e-12,(a if d[0][1]=='t' else b)/max(1e-12,a+b)))
    return s
def fit(X,Y): return max(((kt/10,ko/4) for kt in range(1,41) for ko in range(4,100)),key=lambda k:ll(X,Y,*k))
def judge(n,X,Y,kt,ko):
    p=[1-math.exp(-kt*t-ko*o) for t,o,_ in X]; d=[bool(f['deaths']) for f in Y]
    print(f"{n:44} T {kt:.2f} O {ko:.2f} | {len(Y)} gathers {sum(d)} with a death, expected {sum(p):.1f} | Brier {sum((a-b)**2 for a,b in zip(p,d))/len(d):.4f} | loglik {ll(X,Y,kt,ko):.1f}"); return p,d
sub=lambda X,c:([x for x,f in zip(X,J) if c(f)],[f for f in J if c(f)])
if __name__=='__main__':
    for nm,X in (('old rows',Xo),('new rows',Xn)):
        judge(nm+', base rates',X,J,1.6,14.0); k=fit(X,J); judge(nm+', fitted on both',X,J,*k)
        for a,b in(('mj','nb'),('nb','mj')): k=fit(*sub(X,lambda f:f['src']==a)); judge(f'{nm}, fitted on {a}, tried on {b}',*sub(X,lambda f:f['src']==b),*k); judge(f'{nm}, base rates on {b}',*sub(X,lambda f:f['src']==b),1.6,14.0)
    kt,ko=fit(Xn,J); 
    for n,c in(('Blood +20',lambda f:f['spec']=='Blood' and f['level']==20),('Blood +24',lambda f:f['level']==24),('Brewmaster +20',lambda f:f['spec']!='Blood')): judge(n+' new',*sub(Xn,c),kt,ko)
    # profile of the others' rate
    b=ll(Xn,J,kt,ko); print('95 % of the others rate',[o/4 for o in range(4,100) if ll(Xn,J,kt,o/4)>b-1.92][::1][0],[o/4 for o in range(4,100) if ll(Xn,J,kt,o/4)>b-1.92][-1],'of the tank',[t/10 for t in range(1,41) if ll(Xn,J,t/10,ko)>b-1.92][0],[t/10 for t in range(1,41) if ll(Xn,J,t/10,ko)>b-1.92][-1])
