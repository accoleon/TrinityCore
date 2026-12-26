"""chain.py ARCHIVE KEY LO HI FEATURES: rows of the named features (feature or feature.type)."""
from common import *
label,lo,hi=sys.argv[2],int(sys.argv[3]),int(sys.argv[4]); k=next(i for i,v in KEYS.items() if v[0]==label); s=KEYS[k][3]; run=KEYS[k][1]
g=",".join(map(str,guids(k)))
for f in sys.argv[5:]:
    a=f.split('.'); q="select t,guid,feature,type,payload from event_row where run_id=? and t between ? and ? and guid in (%s) and feature=?"%g+(" and type=?" if len(a)>1 else "")
    for t,gg,ft,ty,p in c.execute(q+" order by t",[run,s+lo*1000,s+hi*1000]+a):
        p=json.loads(p); [p.pop(x,None) for x in ("group","instance","chain","group_id","instance_id")]
        print(f"{sec(k,t):.1f} {SPEC[MEMBERS[gg][2]][:4]} {ft}.{ty} "+" ".join(f"{x}={y}" for x,y in p.items()))
