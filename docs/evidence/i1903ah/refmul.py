import json,sys,statistics as st,bisect
d=json.load(open('i1903q-ref-hoard.json'));c=json.load(open('i1903q-ref-casts.json'))
src=int(sys.argv[1]); spells=[int(x) for x in sys.argv[2].split(',')]; coef=float(sys.argv[3])
casts=sorted([e for e in c if e.get('sourceID')==src and e.get('attackPower')],key=lambda e:e['timestamp'])
ts=[e['timestamp'] for e in casts]
rows=[]
for e in d['events']:
  if e['sourceID']!=src or e['abilityGameID'] not in spells or e.get('hitType')!=1: continue
  i=bisect.bisect_right(ts,e['timestamp'])-1
  if i<0: continue
  cs=casts[i]; ap=cs['attackPower']; v=cs['versatility']/10000
  m=e['unmitigatedAmount']/(ap*coef)
  rows.append((e['timestamp'],e['targetID'],ap,v,e['unmitigatedAmount'],m,m/(1+v),e.get('buffs','')))
print('n',len(rows))
for k,idx in (('ap',2),('vers',3),('unmit',4),('mul',5),('mul/vers',6)):
  print(k, round(st.median([r[idx] for r in rows]),4))
for r in rows[:int(sys.argv[4]) if len(sys.argv)>4 else 3]: print(r[:7]); print('  buffs',r[7])
