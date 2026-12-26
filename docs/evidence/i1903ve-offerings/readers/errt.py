import sys
lab=set(sys.argv.pop(2).split(',')); lo=float(sys.argv.pop(2)); hi=float(sys.argv.pop(2)); feats=sys.argv.pop(2).split(',')
from common import *
for k,(l,run,inst,start,end) in KEYS.items():
    if l not in lab: continue
    g=','.join(map(str,guids(k)))
    print('=====',l,ROUTE[k])
    for f in feats:
        pass
    q=' or '.join("(feature='%s' and type='%s')"%tuple(f.split('.')) for f in feats)
    for t,gg,f,ty,x,y,p in c.execute(f"select t,guid,feature,type,x,y,payload from event_row where run_id=? and t between ? and ? and guid in ({g}) and ({q}) order by t",(run,start+lo*1000,start+hi*1000)):
        d=json.loads(p); 
        for z in('boss','group','party','run','leader','instance'): d.pop(z,None)
        print(f"{sec(k,t):6.1f} {SPEC[MEMBERS[gg][2]][:6]} {f}.{ty} ({x:.0f},{y:.0f}) "+' '.join(f"{a}={b}" for a,b in d.items())[:330])
