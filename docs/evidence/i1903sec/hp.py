from h import *
# every gather the tank's health stopped, all keys: how long after begin, contact, hp
for i in sorted(K):
    s=K[i][0]
    for t,p in c.execute("select t,payload from event_row where instance_id=? and feature='pull' and type='chain' order by t",(i,)):
        d=json.loads(p)
        if d.get('why')=='tank_health' or d.get('reason')=='tank_health':
            print('a'+'abcdefghijklmn'[i-1],K[i][1],round((t-s)/1000,1),{k:v for k,v in d.items() if k not in('run','group','feature','type')})
