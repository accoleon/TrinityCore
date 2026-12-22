"""rav.py PKL..: Ravage casts to +60: a party, enemies a cast, hits"""
from common import *
import statistics as st
def go(P):
    t=sorted(h[0] for h in P['hits'] if h[1]=='Feral' and h[2] in(441591,441585,441602) and h[0]>-10 and h[0]<60); g=[]
    for x in t:
        if g and x-g[-1][0]<.4: g[-1].append(x)
        else: g.append([x])
    return [len(x) for x in g]
R=pickle.load(open('ref.pkl','rb')); from collections import Counter
print(Counter(h[2] for h in R['hits'] if h[1]=='Feral' and (R['abil'].get(h[2]) or '')=='Ravage'), go(R))
for f in sys.argv[1:]:
    a=[go(P) for P in pickle.load(open(f,'rb')).values()]; print(f,round(st.mean(len(x) for x in a),1),'casts, enemies',round(st.mean(y for x in a for y in x),1),a[:4])
