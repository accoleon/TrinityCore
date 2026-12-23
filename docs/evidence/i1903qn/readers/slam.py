import sys,json; sys.path.insert(0,'r'); import mj
P=next(mj.load("h/qf",['bb']))
g=next(k for k in P['mem'] if P['mem'][k]=='Blood')
e=[x for x in P['enc'] if x[3]=='kill'][0]
for x in P['ev']:
    t=x[0]-e[1]
    if 250<=t<=263 and x[1]==g and ((x[2],x[3]) in (('damage','taken'),('rotation','defensive_order'),('controller','order'),('cooldown','cast'),('controller','defensive_hit')) or x[3]=='aura'):
        d=x[4]
        if d.get('spell') in (55233,48792,1235129,48707,1235125,49998,195181,49028) or x[3] in('defensive_hit','defensive_order'): print(round(t,2),x[2],x[3],json.dumps({k:d[k] for k in d if d[k] not in('',0,None,False,-1)})[:330])
