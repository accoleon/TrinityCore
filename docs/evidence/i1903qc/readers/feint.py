import sys,json,collections as C;sys.path.insert(0,'readers')
from mj import load
for d in('po','no'):
  for P in load(d):
    if P['lv']!=24: continue
    g=[k for k in P['mem'] if P['mem'][k]=='Subtlety'][0]
    L=[];hits=[]
    for e in P['ev']:
        q=e[4]
        if e[1]==g and e[2] in('rotation','timeline') and q.get('spell') in(1966,5277,31224,185311) and e[3] in('cast_verified','cast_unverified','defensive_order','defensive'):
            L.append((round(e[0],1),e[3][:9]+(':'+q['what'] if q.get('what') else ''),q['spell'],(q.get('drivers') or '')[:60],q.get('result','')))
        if e[1]==g and e[3]=='taken' and q['spell'] in(1234681,1235125,1234734) and q['kind']=='spell': hits.append((round(e[0],1),q['spell'],round((q['damage']+q['absorbed'])/q['max_hp'],2)))
    if not hits: continue
    print('=====',d,P['s']); lo=hits[0][0]-10
    for x in sorted([x for x in L if x[0]>lo and x[0]<hits[-1][0]+2]+hits,key=lambda x:x[0])[:75 if P['s'] in('bc',) else 0]: print('  ',x)
