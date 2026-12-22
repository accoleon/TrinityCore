"""back.py RUN: the walk to the Sentinel of Winter after route pull 21's last creature: seconds from that death to the boss's pull, the farthest the tank goes back (yards of the straight line past the place of that death, away from the boss), seconds of fights on the way and their creatures, when the walk to him ends"""
import sys, budget as B, math
run=sys.argv[1]; d={'7':('run7','5','r7-5'),'8':('run8','6','r8-6')}[run]
B.DB,B.RUN,B.PK=f'{B.W}/{d[0]}.sqlite',d[1],f'{B.W}/pk/{d[2]}.pkl'
BOSS=(4588,-5211)
for P in B.load():
    if not P['raw'][6] or 21 not in P['pd']: continue
    a,b=P['pd'][21],P['raw'][6]; pos=[(t,x,y) for t,m,x,y in P['f']['pos'] if m=='Brew' and a<=t<=b]
    d0=math.dist(pos[0][1:],BOSS); far=max(pos,key=lambda p:math.dist(p[1:],BOSS)); f=[s for s in range(int(a),int(b)) if P['cls'][s]=='fight']
    yd=sum(math.dist(p[1:],n[1:]) for p,n in zip(pos,pos[1:]))
    print(P['s'],P['lv'],f"pull 21 dead {a:.0f}, boss {b:.0f}: {b-a:.0f} s, {yd:.0f} yd walked; from {d0:.0f} yd to him back to {math.dist(far[1:],BOSS):.0f} at {far[0]:.0f}; fights {len(f)} s, from the farthest place on {b-far[0]:.0f} s")
