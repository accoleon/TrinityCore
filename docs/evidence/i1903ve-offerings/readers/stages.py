"""stages.py ARCHIVE: per key the gathered/cleared times of every pull to the boss, the last placing's end and the boss"""
import sys
from common import *
for k,(l,run,inst,start,end) in KEYS.items():
    b=boss_at(k) or end
    ga=[f"{sec(k,t):.0f}/{p.get('chain')}" for t,_,p in rows(k,'pull','chain',hi=b) if p.get('result')=='gathered']
    st=[f"{sec(k,t):.0f}/{p.get('chain')}" for t,_,p in rows(k,'pull','chain',hi=b) if p.get('result') in('start','begin','begins','opened')]
    cl=[f"{sec(k,t):.0f}" for t,_,p in rows(k,'pull','pull',hi=b) if p.get('result')=='cleared']
    rp=[f"{sec(k,t):.0f}/{p.get('route_pull')}" for t,_,p in rows(k,'pull','route_pull',hi=b)]
    en=[sec(k,t) for t,_,p in rows(k,'gate','use_end',hi=b) if p.get('use_entry')==245821 and p.get('result')=='landed']
    ga6=[sec(k,t) for t,_,p in rows(k,'gate','use_end',hi=b) if p.get('use_entry')!=245821 and p.get('result')=='landed']
    dn=[sec(k,t) for t,_,p in rows(k,'gate','done',hi=b)]
    ds=[(t,a) for t,a in c.execute(f"select t,amount from damage_done where run_id=? and t between ? and ? and guid in ({','.join(map(str,guids(k)))})",(run,start,b))]
    def dps(a,z): return sum(x for t,x in ds if start+a*1000<=t<start+z*1000)/(z-a)/1e6
    print(l,ROUTE[k][:8],'route',' '.join(rp),'| gathered',' '.join(ga),'| cleared',' '.join(cl),'| sixth',f"{(ga6+[0]*6)[5]:.0f}",'last placed',f"{en[-1] if en else 0:.0f}",'done',[round(x) for x in dn],'boss',f"{sec(k,b):.0f}", 'dps',' '.join(f"{dps(a,a+20):.1f}" for a in range(20,260,20)))
