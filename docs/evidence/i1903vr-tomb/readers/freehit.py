"""freehit.py SET...: what a held or freed member hit by Pulverize off the tank did in the 9 s before: avoid rows, place orders, distance to the Avatar each half second."""
import sys
from ev import *
from sec import at
from pair import pairs
import math
for d in sys.argv[1:]:
    for S in base.keys(d):
        for w,ms,b,land,A in pairs(S):
            for r in [r for r in S['taken'] if r[4]==1240280 and r[1]!=S['tank'] and abs(r[0]-land)<1]:
                g=r[1];D=[]
                for k in range(-18,2):
                    p,a=at(S,g,land+k/2),at(S,A,land+k/2);D.append(round(math.dist(p,a)) if p and a else None)
                print(d,S['label'],round(land,1),S['members'][g][:2],'ticks',[round(x[0]-land,1) for x in S['taken'] if x[1]==g and x[4]==1241464 and w-1<x[0]<land+4],'yd by half seconds',D)
                for x in S['ev']:
                    if x[1]==g and land-9<=x[0]<=land+.6 and (x[3]=='hazard' or x[3]=='order' and x[4].get('kind')=='place' or x[3] in('root_free',)):
                        p={k:v for k,v in x[4].items() if k in('what','held','left_ms','path_yd','why','need','state','reason','travel','late','name','edge_yd','free_ms','escaping','spell_id','lasted_ms','by')}
                        if p.get('what') in('ground','reach_seen'): continue
                        print('    %.2f'%(x[0]-land),x[3],p)
