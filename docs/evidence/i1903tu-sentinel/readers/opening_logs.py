"""opening_logs.py logs.pkl: Sentinel of Winter's place (map yards) through the first 20 s and as each Raging Squall begins; yards she goes from second 1 to the first cast; the members' distance to the first landing spots afterwards."""
import pickle,sys,math,bisect
R=pickle.load(open(sys.argv[1],'rb'))
from geo_lib import at
def b(o,t):
    v=o['B']; k=bisect.bisect_left(v,(t,)); c=[p for p in v[max(0,k-1):k+1]]; p=min(c,key=lambda p:abs(p[0]-t)) if c else None
    return p[1:] if p and abs(p[0]-t)<4000 else None
f=lambda p:f'{p[0]:.0f},{p[1]:.0f}' if p else '-'
def tank(o): return next(u for u,s in o['sp'].items() if s[1] in('Blood','Guardian','Protection','Brewmaster','Vengeance'))
for r,o in sorted(R.items()):
    tk=o['P'][tank(o)]; T=[at(tk,t*1000,4000) for t in (1,3,5,8,11)]; B=[b(o,x) for x in o['beg']]; TB=[at(tk,x,4000) for x in o['beg']]
    print(r,'tank at 1,3,5,8,11 s:',' '.join(map(f,T)),'| at squalls: tank',' '.join(map(f,TB)),'| boss',' '.join(map(f,B)),'| moved',round(math.dist(T[0] or T[1],TB[0])) if (T[0] or T[1]) and TB[0] else '-','yd')
