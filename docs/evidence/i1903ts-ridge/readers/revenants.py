"""revenants.py KEYS: the Glacial Revenants in the first 45 s of the ridge gather, logs and keys: for each its first and last blow against the first ridge blow and where it stood at its first blow."""
import base,sys,glob,statistics as st,collections as C
from sec import at
def row(n,S):
    o=S['from'];d={}
    for r in S['dealt']:
        if S['unit'].get(r[2],(0,''))[1]=='Glacial Revenant': a=d.setdefault(r[2],[r[0]-o,r[0]-o]);a[1]=r[0]-o
    v=[]
    for u,(a,b) in sorted(d.items(),key=lambda x:x[1]):
        if a<45 and b>0: p=S['pos'].get(u);q=min(p,key=lambda x:abs(x[0]-o-a)) if p else None;v.append((round(a),round(b),q and (round(q[1]),round(q[2]))))
    print(n,len(v),v);return len(v)
L=[row(f[4:-4],base.log(f[4:-4])) for f in sorted(glob.glob('log-*.pkl'))]
print('logs: median',st.median(L),C.Counter(L))
A=C.defaultdict(list)
for d in sys.argv[1:]:
    for S in base.keys(d): A[row(d+' '+S['label'],S)].append(sum(1 for t,g in S['dead'] if t<=S['to']))
for k in sorted(A): print('Revenants',k,'keys',len(A[k]),'with a death',sum(x>0 for x in A[k]),'wipes (4 or more deaths)',sum(x>=4 for x in A[k]))
