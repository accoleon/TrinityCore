import json,bisect,statistics as st,sys
D='/home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-13/docs/evidence/i1763-enh6/'
d=json.load(open(D+'retail-enh-damage-resources.json')); c=json.load(open(D+'retail-enh-casts-resources.json')); t=json.load(open(D+'retail-enh-totemic-rebound.json'))
cs=sorted((x['timestamp'],x['attackPower']) for x in c if x.get('resourceActor')==1 and x.get('attackPower')); ts=[a for a,_ in cs]
st_ev=[]; cur=0
for e in sorted(t,key=lambda e:e['timestamp']):
  if e['type']=='applybuff': cur=1
  elif e['type']=='applybuffstack': cur=e['stack']
  elif e['type']=='removebuff': cur=0
  st_ev.append((e['timestamp'],cur))
sts=[a for a,_ in st_ev]
for sp in (458267,455622):
  r=[]
  for x in d:
    if x['abilityGameID']!=sp or x['type']!='damage' or not x.get('unmitigatedAmount'): continue
    i=bisect.bisect_right(ts,x['timestamp'])-1; j=bisect.bisect_right(sts,x['timestamp'])-1
    s=st_ev[j][1] if j>=0 else 0
    r.append((x['unmitigatedAmount']/cs[i][1], s))
  print(sp,len(r),'perAP med %.2f'%st.median(a for a,_ in r),'stack med',st.median(s for _,s in r),'per AP / (1+0.1*stack) med %.2f'%st.median(a/(1+.1*s) for a,s in r))
