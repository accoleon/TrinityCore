import sys,collections as C;sys.path.insert(0,'readers')
from mj import load
for d in('no','po'):
  out=C.defaultdict(list)
  for P in load('../../i1903qc/work/'+d):
    for nm,a,b,*_ in P['enc']:
      if 'Hoard' not in nm: continue
      E=[e for e in P['ev'] if a<=e[0]<=b]
      sup=[]
      for e in E:
        if e[2:4]==('damage','taken') and e[4]['spell']==1234734 and (not sup or e[0]-sup[-1]>12): sup.append(e[0]-1.4)
      for i,s in enumerate(sup):
        c={e[4]['cast_id'] for e in E if e[2:4]==('controller','order') and e[4]['kind']=='soak' and s<=e[0]<s+15}
        out[i+1].append(len(c))
  print(d,dict(out))
