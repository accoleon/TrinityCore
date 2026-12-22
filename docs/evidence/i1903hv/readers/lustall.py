# every lust decision with the haste ready, both runs
from common import *
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='controller' and type='lust_schedule' order by guid,t",(R,)):
    d=J(p)
    if d['result']=='not_ready': continue
    print(names.get(g,'?')[-2:],t//1000%100000,d['result'],'cr',d['creatures'],'fight',round(d['fight_s']),'worth',round(d['worth'],2),'cast',round(d['cast_worth'],2),'hold',round(d['hold_worth'],2),'next',d['next_pull'],'in',round(d['next_in_s']),'nw',round(d['next_worth'],2),'pace',round(d['pace'],1))
