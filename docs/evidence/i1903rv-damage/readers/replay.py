# the cut of route blood's and 24460440's gathers of the older sets asked again with the new ratios, pace and second of the log
from lib import *; import json
import re
rows=[tuple(map(float,m)) for m in re.findall(r'\(2825, (\d+), (\d+), (\d+), (\d+), ([\d.]+)\)',open('/home/accoleon/wowmidnight/stacks/active/i1903rv/tree/sql/updates/characters/bots/bots_2_data_bot_dungeon_pace.sql').read())]
def spare(route,lv,sec,forces,bosses,pen=0):
    w=[r for r in rows if r[0]==route]; pace=w[0][4]*(1+.88*(1.1**(lv-20)-1)); at=0
    for _,s,f,b,_p in w:
        at=s
        if f>=forces and b>=bosses: break
    boss=max((r for r in w if r[3]<=bosses),key=lambda r:(r[3],-r[1]))
    if bosses and forces>=boss[2]: at=min(at,boss[1]+(forces-boss[2])*w[-1][1]/w[-1][2])
    if at: own=min(max((sec-pen)/at,.8),1.3); pace+=(own-pace)*at/(at+600)
    left=w[-1][1]-at; return 1920-sec-left*pace-60,left/w[-1][1],pace
for p,route,rid,ch in ((J+'rh.sqlite','blood',1,1100),(J+'qt.sqlite','blood',1,1100),('/tmp/rv/rm.sqlite','log-24460440',11,None)):
    for i,P in enumerate(ours(p,route)):
        f=[(t,json.loads(x)) for t,x in P.d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='run' and type='keystone_forces' order by t",(P.run,P.inst))]
        for t,pl in P.d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='capacity' and json_extract(payload,'$.reason')='spare' order by t",(P.run,P.inst)):
            d=json.loads(pl); fr=[x for u,x in f if u<=t]; F=(fr[-1].get('forces') or fr[-1].get('total') or fr[-1].get('now') or 0) if fr else 0
            s,rl,pc=spare(rid,P.lv,(t-P.st)/1000,F,1); av=(d['whole_deaths']-d['parts_deaths'])/.35*.17
            share=max(0,s)*min(1,av/(.45*min(1,max(.2,rl)))); lo,hi=av*120,av*270
            print(p[-9:-7],i,d['chain'],'forces',F,'spare old %.0f new %.0f pace %.2f | avoids %.3f worth %.0f (all the tank: %.0f) against +%.0f s ->'%(d['spare_s'],s,pc,av,max(share,lo),max(share,hi),d['parts_extra_s']),'cut' if max(share,lo)>=d['parts_extra_s'] else 'whole')
