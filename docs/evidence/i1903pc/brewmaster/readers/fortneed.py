# Each Fortifying Brew the controller ordered: the lowest health the tank reaches in the 4 s after it with that brew's effects taken out
# (hits divided by 0.8, its own heal dropped), from the last health sample before the cast: the event's own hp_pct is read after the heal. python3 fortneed.py NAME ...
import json,sys
from aut import keys
for dbn in sys.argv[1:]:
  for d,inst,st,ru,g,M,k in keys(dbn):
    r=[(t,json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and type='defensive_order' and payload like '%115203%' and t between ? and ? order by t",(ru,g,st+30000,st+130000))]
    r=[x for x in r if 'hp_pct' in x[1]]
    if not r: continue
    t0=r[0][0]; ts,h,mx=d.execute('select t,hp,max_hp from member_sample where run_id=? and guid=? and t<? order by t desc limit 1',(ru,g,t0)).fetchone(); hp=100*h/mx
    nm=d.execute('select name from keystone_member where guid=?',(g,)).fetchone()[0]
    tick=d.execute("select original from damage_taken where run_id=? and guid=? and spell=124255 and t<=? order by t desc limit 1",(ru,g,t0)).fetchone()[0]
    ev=[(t,-(x or 0)/(0.8 if t>=t0 else 1)) for t,x in d.execute('select t,health_removed from damage_taken where run_id=? and guid=? and t between ? and ?',(ru,g,ts+1,t0+4000))]
    ev+=[(t,e or 0) for t,sp,e in d.execute('select t,spell,amount from heal_done where run_id=? and target in(select id from unit where name=?) and t between ? and ?',(ru,nm,ts+1,t0+4000)) if sp not in(120954,115203)]
    c=low=hp
    for t,x in sorted(ev): c=min(100,c+100*x/mx); low=min(low,c)
    print(dbn,inst,f'{(t0-st)/1e3:.1f} s health {hp:.0f} pool {2000*tick/mx:.0f}% of maximum, lowest without it {low:.0f}, tank dead {round((k-st)/1e3) if k else "no"}')
