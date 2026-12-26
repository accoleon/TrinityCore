"""sheltermoves.py SET...: shelter orders that send a member from one shelter to another while the Avatar lives, and those given while a Pulverize runs (4.2 s from its cast), by `via`; the members of the party more than 20 yd from the healer over the next 12 s."""
import sys,math
from ev import *
from sec import at
for d in sys.argv[1:]:
    K=C.Counter();n=0;seen=set()
    for S in base.keys(d):
        if not any(r[3]==241869 and r[0]>=S['from']-1 for r in S['dealt']): continue
        n+=1;lo,hi,end=fight(S);cur={};P=casts(S,1240280)
        for x in S['ev']:
            if x[2]=='shelter' and x[3]=='target' and x[1] in S['members'] and x[4].get('result')=='picked':
                i=x[4]['index'];o=cur.get(x[1]);cur[x[1]]=i
                if o is not None and o!=i and lo<=x[0]<=hi:
                    pv=any(0<=x[0]-b<=4.2 for b in P);K[('during Pulverize' if pv else 'other',x[4]['via'])]+=1
                    if pv:
                        far=max((math.dist(at(S,g,t),at(S,S['healer'],t)) for g in S['members'] for t in range(int(x[0]),int(x[0])+12) if at(S,g,t) and at(S,S['healer'],t)),default=0)
                        print('  ',d+S['label'],round(x[0],1),S['members'][x[1]][1],o,'->',i,x[4]['via'],'path',round(x[4]['path_yd']),'wind in',x[4]['ms_until_wind'],'farthest from the healer in 12 s %.0f yd'%far);seen.add((S['label'],round(x[0]/6)))
    print(d,'fights',n,'parties sent to another shelter during a Pulverize',len({s for s,_ in seen}),dict(K))
