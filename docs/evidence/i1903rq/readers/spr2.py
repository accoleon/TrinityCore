import ev
for k,a in (('rgab',465),('rgac',416),('rgad',412),('rgba',590),('rgbb',730),('rgbc',826),('rgbd',840)):
    o=[]
    for t,s,n,by,x,y,z,p in ev.rows(k,"type='move_ability'",a-125,a+62):
        if s[:3]=='Sub' and p.get('name') in('Sprint','Shadowstep') and p.get('result')=='ok' and (p['name']=='Sprint' or t>a): o.append((round(t),p['name'],round(p['walk_yd']),p['why']))
    print(k,a,o)
import json
