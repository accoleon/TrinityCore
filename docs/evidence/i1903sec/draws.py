from h import *
# consecutive draws of one gather whose gap is above 5 s while the target is the next leg: seconds lost
from collections import defaultdict
tot=defaultdict(float); n=defaultdict(int)
for i in sorted(K):
    s=K[i][0]; last=None; tgt=None
    for t,p in c.execute("select t,payload from event_row where instance_id=? and feature='pull' and type='chain' order by t",(i,)):
        d=json.loads(p); r=d['result']
        if r=='target': tgt=(t,d)
        if r=='draw':
            if tgt and tgt[1].get('spawn_id')==d.get('spawn_id') and t-tgt[0]>5000 and last and t-last<30000 and tgt[1]['distance']<45:
                print('a'+'abcdefghijklmn'[i-1],K[i][1],round((t-s)/1000),d['name'],d['spawn_id'],'spell',d['spell'],'target dist',round(tgt[1]['distance']),'draw dist',round(d['distance']),'waited',round((t-tgt[0])/1000,1)); tot[K[i][1]]+=(t-tgt[0])/1000; n[K[i][1]]+=1
            last=t
print(dict(tot),dict(n))
