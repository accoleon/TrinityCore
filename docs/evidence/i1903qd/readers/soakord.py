import sys,collections as C,json;sys.path.insert(0,'readers')
from mj import load
n=0
for d in('no','po'):
  c=C.Counter()
  for P in load('../../i1903qc/work/'+d):
    for nm,a,b,*_ in P['enc']:
        if 'Hoard' not in nm: continue
        sup=[]
        for e in P['ev']:
            if a<=e[0]<=b and e[2:4]==('damage','taken') and e[4]['spell']==1234734 and (not sup or e[0]-sup[-1]>12): sup.append(e[0]-1.4)
        for e in P['ev']:
            if a<=e[0]<=b and e[2:4]==('controller','order') and e[4]['kind']=='soak' and e[4]['state']=='issued':
                s=max([y for y in sup if y<=e[0]],default=None)
                if s is None: continue
                r=P['mem'].get(next((g for g,v in P['mem'].items() if e[4]['bot'][:4]==v),0)) 
                who={'Kedr':'tank','Brae':'healer'}.get(e[4]['bot'][:4],'dealer')
                c[(who,int(min(e[0]-s,14)),e[4].get('hit_loss_pct',e[4].get('loss_pct')) not in(None,0))]+=1
                if n<2: print(json.dumps(e[4])); n+=1
  print(d,{w:sorted((k[1],k[2],v) for k,v in c.items() if k[0]==w) for w in('tank','healer','dealer')})
