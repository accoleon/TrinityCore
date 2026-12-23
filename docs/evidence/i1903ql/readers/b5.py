from w import *
for s in('no','po','qf'):
  o=[]
  for P in mj.load(s+'/p'):
    for t,g,f,y,d,x,z in P['ev']:
        if d.get('use_entry')==257419 and y=='pick' and t>250: o.append((P['s'],round(t),d.get('at'),round(d.get('yd'))))
  print(s,o[:14])
# rogue's pass by the incense before 60 s
for P in mj.load('qf/p'):
    m={v:k for k,v in P['mem'].items()};b=(999,0,0);import math;c=[]
    for t,g,f,y,d,x,z in P['ev']:
        if t>60:break
        if g==m['Subtlety'] and x is not None:
            q=math.hypot(x-4330.25,z+5025.93); b=min(b,(q,t,0))
        if g==m['Subtlety'] and f=='damage' and y=='taken' and t<45: c.append(round(t))
    print(P['s'],'nearest %.0f yd at %.0f s'%b[:2],'rogue hit at',c[:4],'stand',[round(e[0]) for e in P['ev'] if e[2]=='pull' and e[3]=='chain' and e[4].get('result')=='stand'][:1])
