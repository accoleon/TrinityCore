from ev import *
from sec import at
from pulv import av
import math
L,O=allsets()
for lab,X in(('log',L),('our',O)):
    near=[];hit=[]
    for n,S in X:
        lo,hi,end=fight(S);A=av(S)
        for b in casts(S,1240280):
            if not lo-5<=b<=hi: continue
            land=next((e[0] for e in S.get('enemy',[]) if e[2]==1240280 and e[1]=='cast' and 0<e[0]-b<6),None)
            if land is None:
                land=next((r[0] for r in S['taken'] if r[4]==1240280 and 0<r[0]-b<6),None)
                if land is None: continue
            for g in S['members']:
                if g==S['tank']: continue
                v=S['pos'].get(g,[]);gap=min((abs(x[0]-land) for x in v),default=9)
                if gap>.12: continue
                p,a=at(S,g,land),at(S,A,land)
                if not p or not a: continue
                h=any(r[1]==g and r[4]==1240280 and abs(r[0]-land)<.6 for r in S['taken'])
                (hit if h else near).append(round(math.dist(p,a),1))
    print(lab,'missed at',sorted(near)[:40],len(near),'| hit at',sorted(hit))
