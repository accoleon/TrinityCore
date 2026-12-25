# eating before the key: per member the use of a dish and the aura that followed; args: sqlite
from d import *
FOOD="(1232917,1219182,1219179,1294727,1284617,1232324,1233713)"
for k in keys(''):
    bad=[]
    for g,(n,sp,ro) in k['M'].items():
        x=[(round((t-k['s'])/1000,1),json.loads(p)) for t,p in c.execute("select t,payload from event_row where run_id=? and guid=? and type in('used','failed') and feature='consumable' and t<? order by t",(k['run'],g,k['s']))]
        x=[(t,p.get('spell'),p.get('result')) for t,p in x if p.get('category')=='well_fed']
        a=[(round((t-k['s'])/1000,1),s,w,d) for t,s,w,d in c.execute("select t,spell,what,duration_ms from member_aura where run_id=? and guid=? and t<? and spell in(select distinct spell from member_aura where spell in"+FOOD+") order by t",(k['run'],g,k['s']))]
        bad.append((n,x,a))
    if any('ae'==n[-2:] for n,_,_ in bad) or k['name']=='ag':
        for b in bad: print(b)
