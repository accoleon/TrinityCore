import json,sys,statistics as st,bisect
d=json.load(open('i1903q-ref-hoard.json'));c=json.load(open('i1903q-ref-casts.json'))
src=int(sys.argv[1]); spells=[int(x) for x in sys.argv[2].split(',')]; coef=float(sys.argv[3])
casts=sorted([e for e in c if e.get('sourceID')==src and e.get('attackPower')],key=lambda e:e['timestamp']);ts=[e['timestamp'] for e in casts]
rows=[]
for e in d['events']:
  if e['sourceID']!=src or e['abilityGameID'] not in spells or e.get('hitType')!=1: continue
  i=bisect.bisect_right(ts,e['timestamp'])-1
  cs=casts[max(i,0)]; v=cs['versatility']/10000
  rows.append((e['unmitigatedAmount']/(cs['attackPower']*coef)/(1+v), set(e.get('buffs','').strip('.').split('.')), e['targetID']))
allb=set().union(*[r[1] for r in rows])
print('n',len(rows),'median',round(st.median([r[0] for r in rows]),3))
for b in sorted(allb):
  w=[r[0] for r in rows if b in r[1]]; wo=[r[0] for r in rows if b not in r[1]]
  if w and wo: print(b, len(w), round(st.median(w),3), len(wo), round(st.median(wo),3), round(st.median(w)/st.median(wo),3))
  elif w: print(b,'always',len(w))
