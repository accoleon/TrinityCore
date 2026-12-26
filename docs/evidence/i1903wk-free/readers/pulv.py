"""pulv.py: every Pulverize landing off the tank, and every death at the pack: who, hurt, distance to the Avatar, root before."""
from ev import *
from sec import at
import math
if __name__!='__main__': raise_=0
L,O=allsets() if __name__=='__main__' else ([],[])
def av(S): return next(r[2] for r in S['dealt'] if r[3]==241869 and r[0]>=S['from']-1)
def root(S,g,t):
    c=[r[0] for r in S['taken'] if r[1]==g and r[4]==1241464 and t-14<=r[0]<=t+6]
    return [round(x-t,1) for x in c]
def aur(S,g,t):
    if 'aura' not in S: return ''
    return [(round(a[0]-t,1),a[3]) for a in S['aura'] if a[1]==g and a[2] in(1241464,1241463) and t-14<=a[0]<=t+6]
if __name__=='__main__': print('PULVERIZE off tank')
for n,S in L+O:
    lo,hi,end=fight(S);A=av(S);pc=casts(S,1240280)
    for r in S['taken']:
        if r[4]==1240280 and lo-2<=r[0]<=hi+5 and r[1]!=S['tank']:
            t=r[0];b=max((x for x in pc if x<t),default=t-4)
            P=lambda g,x:at(S,g,x);d=lambda x:round(math.dist(P(r[1],x),P(A,x)),1) if P(r[1],x) and P(A,x) else None
            dead=[round(x-t,1) for x,g in S['dead'] if g==r[1] and -1<=x-t<15]
            print(n,round(t,1),S['members'][r[1]][1],'hit',round((r[5]+(r[6] or 0))/1e3),'unmit',round((r[7] or 0)/1e3),'maxhp',round((r[9] or 0)/1e3),'hpafter',round((r[8] or 0)/1e3),'cast began',round(b-t,1),'yd at begin/land',d(b),d(t),'tomb ticks',root(S,r[1],t),'dead',dead)
