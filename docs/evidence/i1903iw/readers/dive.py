"""dive.py PKL..: Razor Dive (1238439) on the party, 0 to +60: casts by 5 s, hits, M taken by member, the worst 6 s on one member, creatures diving, Strikers' deaths."""
from common import *
import collections
def show(n,P):
    H=[x for x in P['taken'] if x[2]==1238439 and 0<=x[0]<60]
    m=collections.Counter(); 
    for x in H: m[x[1]]+=(x[3]+x[4])/1e6
    w=max(((sum(y[3]+y[4] for y in H if y[1]==x[1] and x[0]<=y[0]<x[0]+6)/1e6,x[1],round(x[0]),len({y[7] for y in H if y[1]==x[1] and x[0]<=y[0]<x[0]+6})) for x in H),default=0)
    five=collections.Counter(int(x[0]//5) for x in H)
    print(n,'hits',len(H),'per5',[five[i] for i in range(12)],'strikers',len({x[7] for x in H}),'by',{k:round(v,1) for k,v in m.items()},'worst6s',w and (round(w[0],2),*w[1:]),'hit median',round(med([x[3]+x[4] for x in H])/1e3) if H else 0)
R=pickle.load(open('ref.pkl','rb')); 
R=R.get('ref',R) if isinstance(R,dict) else R
try: show('ref',R)
except Exception as e: print('ref',repr(e),list(R)[:5])
for f in sys.argv[1:]:
    for s,P in pickle.load(open(f,'rb')).items(): show(s,P)
