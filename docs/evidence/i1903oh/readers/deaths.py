import sys; sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903oh/work')
from d import *
names=json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ny/work/names.json'))
SP={'tank':'tank','healer':'healer'}
print('deaths before second 200: key, route, second, bot, role; health removed in the last 5 s by the three largest sources (thousands); alive before the death')
for r in ('24460440','23320902','23351536','24953478','27677950'):
    for k in keys(r):
        D=[(e[0],e[1]) for e in ev(k,['died'],0,200) if e[1] in k['M']] or [(e[0],e[1]) for e in ev(k,['death'],0,200) if e[1] in k['M']]
        if not D: print(k['name'],r,'none')
        for t,g in D:
            q=c.execute("select spell,sum(health_removed),count(*) from damage_taken where run_id=? and instance_id=? and guid=? and t between ? and ? group by spell order by 2 desc limit 3",(k['run'],k['inst'],g,k['s']+int(t*1000)-5000,k['s']+int(t*1000)+300)).fetchall()
            print(k['name'],r,'%.1f'%t,k['M'][g][0],k['M'][g][2],[('%s %s'%(names.get(str(s),'melee' if not s else ''),s),round((v or 0)/1e3),n) for s,v,n in q])
