"""Retail Crash Lightning discharge 195592: pre-crit damage per attack power, per weapon enhancement stack count (1252415) at the hit."""
import json,bisect,statistics as st,collections
D='/home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-13/docs/evidence/i1763-enh6/'
d=json.load(open(D+'retail-enh-damage-resources.json')); c=json.load(open(D+'retail-enh-casts-resources.json')); b=json.load(open('/home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-13/docs/evidence/i1763-enh7/retail-buff-1252415.json'))
cs=sorted((x['timestamp'],x['attackPower']) for x in c if x.get('resourceActor')==1 and x.get('attackPower')); ts=[a for a,_ in cs]
ev=[];cur=0
for e in sorted(b,key=lambda e:e['timestamp']):
  if e['type']=='applybuff':cur=1
  elif e['type'] in('applybuffstack','removebuffstack'):cur=e['stack']
  elif e['type']=='removebuff':cur=0
  ev.append((e['timestamp'],cur))
bt=[a for a,_ in ev]
r=collections.defaultdict(list)
for x in d:
  if x['abilityGameID']!=195592 or x['type']!='damage' or not x.get('unmitigatedAmount'):continue
  i=bisect.bisect_right(ts,x['timestamp'])-1; j=bisect.bisect_left(bt,x['timestamp'])-1
  r[ev[j][1] if j>=0 else 0].append(x['unmitigatedAmount']/cs[i][1])
for k in sorted(r): print('stacks',k,'hits',len(r[k]),'perAP med %.2f'%st.median(r[k]),'per stack %.2f'%(st.median(r[k])/max(k,1)))
