"""focus_switch.py: i1903dd run 5's fights with three damage dealers' strikes (27% of the damage) by rule: `tank` the first living creature, `stick`
the largest until it dies, a number R: also changed after 4 s when another has R times its health. Seconds, creature-seconds, seconds at 1-2 alive,
target changes, per party."""
import pack_lib as L
from pulls import fights
def sim(cr,pol,F=.27,D1=.74,A=.63,dt=.25,k=3):
    cr=[[t,h] for t,h in cr];t=cs=low=0.;cur=[None]*k;sw=0;last=[-99]*k
    while any(c[1]>0 for c in cr) and t<400:
        al=[c for c in cr if c[1]>0 and c[0]<=t]
        if al:
            n=len(al);d=D1*n**A*dt;cs+=n*dt;low+=dt*(n<=2)
            for i in range(k):
                hi=max(al,key=lambda c:c[1])
                c=cur[i]
                if c is None or c[1]<=0 or c not in al: cur[i]=hi if pol!='tank' else al[0]; last[i]=t; sw+=1
                elif isinstance(pol,float) and hi[1]>pol*c[1] and t-last[i]>=4: cur[i]=hi;last[i]=t;sw+=1
            for c in al: c[1]-=d*(1-F)/n
            for i in range(k): cur[i][1]-=d*F/k
        t+=dt
    return t,cs,low,sw
for pol in ('tank','stick',2.0,1.5,1.25,1.1):
    tot=[0]*4;np=0
    for s in L.ours('dd5'):
        if s.wiped: continue
        np+=1
        for g in fights(s):
            cr=[(v[0]-g['a'],v[2]/1e6) for v in s.life.values() if g['a']<=v[0]<=g['b'] and v[2]>5e5]
            tot=[a+b for a,b in zip(tot,sim(cr,pol))]
    print(pol,[round(x/np) for x in tot])
