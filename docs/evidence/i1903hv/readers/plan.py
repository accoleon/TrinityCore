# the plan rows of the raid cooldowns in the first pull: which cast each is planned on; argv[3] = parties
from common import *
SV={97462:'Rally',98008:'SLT',108280:'HTT',0:'-'}; W=sys.argv[3].split(',')
for P in parties():
    if P['s'] not in W: continue
    H=[e for e in P['enc'] if 'Hoard' in e[0]]
    if not H: continue
    T,E=H[0][1],H[0][2] or P['end']; last={}; print('==',P['s'])
    lo,hi=P['t0']+(T-2)*1000,P['t0']+E*1000
    for t,p in c.execute("select t,payload from event where run_id=? and feature='controller' and type='cooldown_plan' and t between ? and ? order by t,id",(R,lo,hi)):
        d=J(p); d={'spell':0,'status':'','reason':'','weight':0,'eta_ms':0,'driver':0,**d}
        if d['instance']!=P['inst']: continue
        r=(t-P['t0'])/1000-T; hit=round(r+d['eta_ms']/1000)
        s=(d['what'],d['driver'],round(hit/5),SV.get(d['spell'],d['spell']),d['status'],d['reason'])
        if s in last and r-last[s]<20: continue
        last[s]=r; print(f"  {r:6.1f} {d['what']} hit at {hit} driver {d['driver']} {SV.get(d['spell'],d['spell'])} {d['status']} {d['reason']} weight {d['weight']/1e6:.2f}M")
