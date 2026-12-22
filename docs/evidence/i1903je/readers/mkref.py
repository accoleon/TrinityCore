from common import *
from lib import ref
R=pickle.load(open('../../i1903is/work/ref.pkl','rb'));T0=31.0
r=ref('26582959');pl=r.players();tk=[a for a,v in pl.items() if v['role']=='tank'][0]
f=lambda e:r.fs(e['timestamp'])-T0
thp=[];st=[];cl=[];pos=[]
for dt in('DamageTaken','Healing','Casts'):
  for e in r.events(dt,'Friendlies',check=False):
    if not -60<=f(e)<=200:continue
    a=e.get('sourceID') if e.get('resourceActor')==1 else e.get('targetID')
    if e.get('maxHitPoints') and a==tk:
        thp.append((f(e),100*e['hitPoints']/e['maxHitPoints'])); pos.append((f(e),e['x']/100,e['y']/100))
    if dt=='Healing' and e.get('type')=='absorbed' and e.get('abilityGameID')==115069:st.append((f(e),'tank',115069,e['amount']))
R['thp']=sorted(thp);R['stag']=st;R['tpos']=sorted(pos)
# the pool: inflow less ticks, a purify takes the share cast clears
ev=[(x[0],'in',x[3]) for x in st]+[(x[0],'tick',x[3]+x[4]) for x in R['taken'] if x[1]=='tank' and x[2]==124255]+[(x[0],'pb',0) for x in R['casts'] if x[1]=='tank' and x[2]==119582]
R['stev']=sorted(ev)
pickle.dump(R,open('ref.pkl','wb'))
