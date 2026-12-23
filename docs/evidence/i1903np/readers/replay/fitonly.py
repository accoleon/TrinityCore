"""fitonly.py: the two death constants fitted to both sets for the header in WORK/base.h, with the corrected rows; loglik, Brier, and expected against seen by level and peak."""
import fitnew as N, sys
def peak(f):
    n=int(f['o']['fight_s'])+1; v=[0]*n
    for a,b,e,_,_ in f['life'].values():
        for i in range(max(0,int(a)),min(n,int(b)+1)): v[i]+=1
    return max(v or [0])
k=N.fit(N.Xn,N.J)
for nm,c in (('1,8',(1.0,8.0)),('fit',k)):
    p,d=N.judge(nm,N.Xn,N.J,*c); r=[]
    for lv in(20,24):
        for a,b in((0,8),(8,12),(12,40)):
            i=[j for j,f in enumerate(N.J) if f['level']==lv and a<=peak(f)<b]; r.append('+%d %d-%d: %d seen %d exp %.1f'%(lv,a,b-1,len(i),sum(d[j] for j in i),sum(p[j] for j in i)))
    print('   ',' | '.join(r)); print('   ',' | '.join('%.1f-%.1f: n %d exp %.1f seen %d'%(a,b,len(i),sum(p[j] for j in i),sum(d[j] for j in i)) for a,b in((0,.05),(.05,.1),(.1,.2),(.2,.3),(.3,1.01)) for i in [[j for j in range(len(p)) if a<=p[j]<b]]))
