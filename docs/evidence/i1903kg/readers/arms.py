"""arms.py REF PKL..: the Arms warrior's casts of 0..31 s in order, reference and one line a party: second, ability, S on the first Spirit, x another enemy"""
from common import *
K={12294:'MS',7384:'OP',260798:'EX',163201:'EX',281000:'EX',845:'CL',1464:'SL',167105:'CS',262161:'WB',107574:'AV',227847:'BS',446035:'BS',260708:'SS',1269383:'HS',384318:'RO',376079:'CSp',772:'RD',436358:'DEM'}
def go(P):
    o=[]
    for c in sorted(P['casts'],key=lambda c:c[0]):
        if c[1]=='Arms' and -3<c[0]<31 and c[2] in K: o.append(f"{c[0]:.0f}{K[c[2]]}{'' if c[3]==SPIRIT else 'x' if c[2] in(12294,7384,260798,163201,281000,1464,845,1269383) else ''}")
    return o
r=go(pickle.load(open(sys.argv[1],'rb'))); print('ref',len(r),' '.join(r))
for f in sys.argv[2:]:
    for n,P in list(pickle.load(open(f,'rb')).items()): o=go(P); print(n,len(o),' '.join(o))
