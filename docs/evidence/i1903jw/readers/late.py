"""late.py PKL..: every Effigy of the stand that finished two or more casts: party, summon second, life, dealers' ordered seconds, whether the Spirit was dead or the party wiped by its second cast"""
import sys; sys.path.insert(0,'rd')
from common import *
import subprocess,re
for f in sys.argv[1:]:
    O=pickle.load(open(f,'rb'))
    for l in subprocess.run(['./py','effprio.py','-v',f'x={f}'],capture_output=True,text=True).stdout.splitlines():
        m=re.match(r'\s+(\w\w) (\[.*)',l)
        if not m: continue
        P=O[m[1]]; sd=[x[0] for x in P['done'] if x[4]==SPIRIT and x[6]]
        for b,life,how,n,yd in eval(m[2]):
            if n>=2: print(f,m[1],f'summoned {b} life {life} {how} casts {n} at {yd} yd | Spirit dead',[round(x) for x in sd][:1],'| first deaths',[(round(t),q) for t,q,d in P.get('deaths',[])[:3]])
