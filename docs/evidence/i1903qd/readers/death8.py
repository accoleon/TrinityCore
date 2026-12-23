import sys,math,collections as C;sys.path.insert(0,'readers')
from mj import load
import re
DEF={'Holy':{498:60,642:210,633:420,31821:180,6940:120},'Subtlety':{1966:15,31224:120,5277:120,185311:30,1856:90},'Elemental':{108271:120,198103:300,108281:120},'Arms':{118038:120,97462:180,23920:25,386208:0,202168:25},'Blood':{48707:60,48792:180,55233:90}}
W={('ba',197),('ba14',78),('bb',198),('bc9',199),('bc15',117)}
for P in load('../../i1903qc/work/po'):
  m=P['mem']
  for nm,a,b,*_ in P['enc']:
    if 'Hoard' not in nm: continue
    E=[e for e in P['ev'] if a-5<=e[0]<=b+1]
    seen=set()
    for e in E:
      if e[2:4]!=('damage','taken') or not e[4].get('killed') or e[4]['spell'] not in(1234734,1234846) or e[1] in seen: continue
      seen.add(e[1]); g=e[1];r=m.get(g)
      dead_before=[m[x[1]] for x in E if x[2:4]==('damage','taken') and x[4].get('killed') and x[0]<e[0]-0.01 and x[1] in m]
      last={}
      for x in P['ev']:
        if x[1]==g and x[0]<=e[0] and x[2]=='rotation' and x[3] in('cast_verified','defensive_order') and x[4].get('spell') in DEF.get(r,{}): last[x[4]['spell']]=x[0]
      ready=[s for s,cd in DEF.get(r,{}).items() if s not in last or e[0]-last[s]>cd]
      used={s:round(e[0]-t) for s,t in last.items()}
      so=[(x[4]['bot'][:4],round(x[0]-e[0],1),x[4]['state'],x[4].get('distance') and round(x[4]['distance'])) for x in E if x[2:4]==('controller','order') and x[4]['kind']=='soak' and e[0]-8<=x[0]<=e[0] and x[4]['state'] in('issued','landed')]
      print(P['s'],P['lv'],'%.0f'%(e[0]-a),r,'at',e[5] and (round(e[5]),round(e[6])),'dead before',dead_before,'\n    not used within its cooldown',ready,'used s ago',used,'soak',so, 'last pos',[(round(x[0]-e[0],1),round(x[5]),round(x[6])) for x in E if x[1]==g and x[5] and e[0]-8<=x[0]<=e[0]][::6])
