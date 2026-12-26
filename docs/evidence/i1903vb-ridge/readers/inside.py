"""inside.py SET...: members off the tank whose centre lies within 12 yd of the Avatar as Pulverize lands, by the escape's own `strike_landed` rows and positions: held by a tomb or free."""
import sys
from ev import *
from sec import at
from pulv import av
import math
for grp in sys.argv[1:]:
    n=0;held=[];free=[]
    for d in grp.split(','):
        for S in base.keys(d):
            lo,hi,end=fight(S);A=av(S)
            for u,v in S['ctarget'].items():
                if u!=A: continue
                run=[]
                for t,tg,fl,sp in v+[(9e9,0,0,0)]:
                    if sp==1240280: run.append(t);continue
                    if run and run[0]>=lo-5 and run[-1]<=hi-1:
                        n+=1;t=run[-1]+.25
                        for g,m in S['members'].items():
                            if g==S['tank'] or any(x==g and y<=t for y,x in S['dead'] if t-60<y): continue
                            p,a=at(S,g,t),at(S,A,t)
                            if p and a and math.dist(p,a)<=12:
                                k=any(r[1]==g and r[4]==1241464 and t-2.3<=r[0]<=t+2.3 for r in S['taken'])
                                (held if k else free).append((d+S['label'],round(t),m[1],round(math.dist(p,a),1)))
                    run=[]
    print(grp,'casts',n,'held inside',len(held),'free inside',len(free),'a cast %.2f %.2f'%(len(held)/n,len(free)/n));print('   free:',free[:14])
