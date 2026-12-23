"""size.py: with the corrected projection: deaths against expected by the most creatures alive at once, and by whether the fight had creatures of the one before."""
import fitnew as N, math, sys, collections as C
KT,KO=1.0,8.0
def peak(f):
    n=int(f['o']['fight_s'])+1; v=[0]*n
    for a,b,e,_,_ in f['life'].values():
        for i in range(max(0,int(a)),min(n,int(b)+1)): v[i]+=1
    return max(v or [0])
p,d=N.judge('new rows, 1.0 and 8.0',N.Xn,N.J,KT,KO); pb,_=N.judge('base',N.Xo,N.J,1.6,14.0)
def t(n,c):
    i=[k for k,f in enumerate(N.J) if c(f)]
    if i: print(f"{n:36} {len(i):3} fights {sum(d[k] for k in i):2} with a death | expected base {sum(pb[k] for k in i):5.1f} new {sum(p[k] for k in i):5.1f}")
for lv in (20,24):
    for a,b in((0,5),(5,8),(8,12),(12,16),(16,40)): t(f'+{lv} at most {a}-{b-1} alive at once',lambda f:f['level']==lv and a<=peak(f)<b)
    t(f'+{lv} brought to a fight',lambda f:f['level']==lv and f['d']['beside']>0); t(f'+{lv} brought, 10 and more at once',lambda f:f['level']==lv and f['d']['beside']>0 and peak(f)>=10)
for a,b in ((0,.1),(.1,.2),(.2,.3),(.3,.4),(.4,1.01)):
    i=[k for k in range(len(p)) if a<=p[k]<b]; j=[k for k in range(len(pb)) if a<=pb[k]<b]; print(f'chance {a:.1f}-{b:.1f}: base {len(j)} gathers expected {sum(pb[k] for k in j):.1f} seen {sum(d[k] for k in j)} | new {len(i)} expected {sum(p[k] for k in i):.1f} seen {sum(d[k] for k in i)}')
