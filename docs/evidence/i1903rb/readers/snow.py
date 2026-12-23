"""snow.py: snow field, +20: per second from the first blow of pull 16/17 until pull 24 (or 25) joins: what the puller did: the last pull.leftover answer, chain phase, creatures fought; and the time each route pull is begun"""
from lib import *; import keys,math
for s,k in KEYS:
    if k[0]!='a': continue
    P=load(s,k); o=keys.build(P); pl=o['pulls']; f=lambda r: min(x[0] for x in pl[r]) if pl.get(r) else None
    A=min(f(r) for r in(16,17) if f(r)); print('==',s,k,'first blow %.0f'%A,{r:round(f(r)-A) for r in range(16,28) if f(r)},'Avatar',[round(x[0]-A) for x in pl.get(24,[])][:1])
    last=None
    for e in P['ev']:
        t=e[0]-A
        if not -5<t<175 or e[2]!='pull': continue
        d=e[4]
        if e[3]=='leftover':
            r=(d.get('result'),d.get('why'))
            if r!=last: print('  %.0f leftover'%t,r,{x:(round(y,2) if isinstance(y,float) else y) for x,y in d.items() if x in('spawn','route_pull','death_chance','chance','limit','tank_chance','creatures','kill_s','walk_s','alone','together','added','left_s','fighting')}); last=r
        elif e[3] in('chain',) and d.get('result') in('begin','collapsed','gathered','pack_drawn','draw','stand','goes_on','collapse_bound','regroup','sheltered','skipped','added','party_approach','wind_wait','wait'): print('  %.0f chain'%t,d.get('result'),d.get('chain'),d.get('why') or d.get('reason') or '',d.get('name') or '',d.get('route_pulls') or '',round(d.get('tank_hp_pct') or 0))
        elif e[3] in('capacity','jail','walk_plan','jailer','wind') : print('  %.0f %s'%(t,e[3]),{x:(round(y,2) if isinstance(y,float) else y) for x,y in d.items() if x in('result','why','route_pulls','proj_death_chance','proj_kill_s','limit','chosen','stopped','beside','refused','next_chance','reason')})
