import sys,collections,pickle,statistics as st
from pathlib import Path; sys.path[:0]=[str(Path(__file__).resolve().parent.parent/'i1903eu'),str(Path(__file__).resolve().parent)]
import ours_need as O
from projlib import HP
A=collections.defaultdict(list); D=collections.defaultdict(list)
X=[];
import math
for k in O.SETS:
    for f in pickle.load(open(f"/tmp/fi/g_{k}.pkl","rb")):
        for e,ids in ((245855,(1238725,1238687)),(241816,(1238439,1238440))):
            z=[v[0] for v in f['life'].values() if v[2]==e]; t=[x[0] for x in f['taken'] if x[3] in ids]
            m=[x[0] for x in f['taken'] if x[2]==e]
            if z and t: A[e].append(min(t)-min(z+m)); D[e].append(min(t)-(f['o'].get('draw_s') or 0))
        # own healing of the others against the party's damage: 5 s bins
q=lambda v:[round(x,1) for x in st.quantiles(v,n=10)]
for e in A: print(e,len(A[e]),'first hit to first spike deciles',q(A[e]),'from the stand',q(D[e]))
