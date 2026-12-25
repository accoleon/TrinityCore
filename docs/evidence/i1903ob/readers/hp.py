import sys; sys.path.insert(0,'/tmp/ob')
from d import *; from sum import casts
import pickle
L=pickle.load(open('/tmp/ob/logev.pkl','rb')); ab=L['ab']
lt=[z for z in L['dt'] if z['targetID']==821]
print('LOG tank lost per 10 s (M):',[(x,round(sum(z.get('amount',0) for z in lt if x<=z['t']<x+10)/1e6,2)) for x in range(20,130,10)])
for k in keys():
    tank=[g for g in k['M'] if k['M'][g][2]=='tank'][0]
    S=c.execute("select (t-?)/1000.0,100.0*hp/max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t",(k['s'],k['run'],tank,k['s']+20000,k['s']+135000)).fetchall()
    mn=[]
    for x in range(20,135,5):
        v=[h for t,h in S if x<=t<x+5]; mn.append('%d'%min(v) if v else '-')
    dt=[(x,round((c.execute("select sum(health_removed) from damage_taken where run_id=? and instance_id=? and guid=? and t between ? and ?",(k['run'],k['inst'],tank,k['s']+x*1000,k['s']+x*1000+9999)).fetchone()[0] or 0)/1e6,2)) for x in range(20,130,10)]
    ks=[round(t,1) for t,s in casts(k,tank,15,125) if s==121253]
    print(k['name'],'min hp per 5 s from 20:',' '.join(mn)); print('    lost',dt); print('    KS gaps>6',[(a,round(b-a,1)) for a,b in zip(ks,ks[1:]) if b-a>6])
