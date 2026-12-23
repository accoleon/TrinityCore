"""gaps.py set key a b: every second of a gap, each member's place and yards moved in that second (T from the Sentinel's end)."""
from lib import *
import sys
s,k,a,b=sys.argv[1:5]; db=con(s); pl=players(db,KEYS[k]); o=[x for x in encs(db,KEYS[k]) if 'Sentinel' in x[1]][-1][3]
a,b=int(a),int(b); P={q:pos(db,g,o+a*1000-4000,o+b*1000+4000) for g,q in pl.items()}
for i in range(a,b+1):
    row=[]
    for q in ('Blood','Holy','Arms','Ele','Sub'):
        x=at(P[q],o+i*1000); y=at(P[q],o+i*1000-1000)
        row.append('%s %5.0f %6.0f %4.1f'%(q[:2],x[0],x[1],math.dist(x,y)))
    print('%4d '%i+' | '.join(row))
