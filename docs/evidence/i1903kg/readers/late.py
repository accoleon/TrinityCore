"""late.py PKL..: the parties split by whether their Feral pressed Incarnation by +8 s or stood out of the fight: damage to +20/+60, on the Spirit to +31, its death, wipes"""
from common import *
for f in sys.argv[1:]:
    G=C.defaultdict(list)
    for n,P in pickle.load(open(f,'rb')).items():
        i=next((c[0] for c in sorted(P['casts'],key=lambda c:c[0]) if c[1]=='Feral' and c[2]==102543 and c[0]>-10),99)
        s=lambda h:sum(x[3] for x in P['done'] if 0<=x[0]<h)/1e6
        k=next((x[5] for x in sorted(P['done'],key=lambda x:x[0]) if x[4]==SPIRIT and x[0]>-15),None)
        dead=next((x[0] for x in P['done'] if x[5]==k and x[6]),None)
        G[i<8].append((s(20),s(60),sum(x[3] for x in P['done'] if x[5]==k and -10<=x[0]<31)/1e6,dead,sum(t<90 for t,*_ in P.get('deaths',[]))>3))
    for b,v in sorted(G.items(),reverse=True): print(f,'Feral at the stand' if b else 'Feral late        ',len(v),'parties, to +20/+60 %.0f/%.0f M, on the Spirit %.1f M'%tuple(med([x[i] for x in v]) for i in range(3)),'dead at',sorted(round(x[3]) for x in v if x[3]),'four deaths by +90 in',sum(x[4] for x in v))
