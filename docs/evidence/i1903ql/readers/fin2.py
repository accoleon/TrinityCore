from w import *
import math
P=next(mj.load('qf/p',['bd']));m={v:k for k,v in P['mem'].items()};c=0
for t,g,f,y,d,x,z in P['ev']:
    if 308<=t<=315 and g==m['Arms'] and (f,y) in(('rotation','cast_verified'),('steer','leg'),('owner','claim'),('encounter','walk'),('rotation','cast'),('avoid','hazard')) and c<14: c+=1;print(round(t,1),y,(x and round(x),z and round(z)),{k:v for k,v in d.items() if k in('spell','caller','owner','what','target','why')})
P=next(mj.load('qf/p',['ba']));c=0
for t,g,f,y,d,x,z in P['ev']:
    if 192<=t<=197.6 and g=={v:k for k,v in P['mem'].items()}['Blood'] and f=='damage' and y=='taken' and (d.get('health_removed') or d.get('absorbed')): print('ba',round(t,1),d['source'],d.get('spell'),d['outcome'],round(100*(d.get('health_removed') or 0)/d['max_hp']),'abs',round(100*(d.get('absorbed')or 0)/d['max_hp']),'hp',round(100*d['hp']/d['max_hp']))
for s in('no','po','qf'):
    A=C.Counter();F=N=0
    for P in mj.load(s+'/p'):
        for e in P['ev']:
            d=e[4]
            if e[2]=='pull' and e[3]=='engaged' and d.get('entry')==244696: A[d['name']]+=1
            if e[2]=='pull' and e[3]=='stand_pack' and d['fighting']>=8:
                F+=d['fighting'];N+=d['fighting']-d['on_tank']-sum(1 for u in str(d.get('far','')).split(';') if u.startswith('244696:') and ':none:' in u)
    print(s,dict(A),'off tank without 244696: %.1f%% of %d'%(100*N/F,F))
