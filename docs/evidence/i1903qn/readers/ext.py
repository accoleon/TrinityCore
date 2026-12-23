import sys,json; sys.path.insert(0,'r'); import mj,collections as C
for s in ("qf","no","po"):
  for P in mj.load("h/"+s):
    if P['lv']!=24: continue
    m=P['mem']
    for e in P['enc']:
        o=[]
        for x in P['ev']:
            if e[1]-8<=x[0]<=e[2] and (x[2],x[3])==('controller','order') and x[4].get('kind')=='external' and x[4].get('state') in('fired',):
                d=x[4]; o.append(f"{x[0]-e[1]:.0f}:{d['spell']}>{str(d.get('target'))[:4]}/{d.get('driver_spell')}")
        print(s,P['s'],e[3],*o)
