import json,collections,statistics as st
d=json.load(open('ref-hoard.json'))
ev=[e for e in d['events'] if e.get('sourceID')==5]
src=[e for e in ev if e['abilityGameID']!=22482]
bf=[e for e in ev if e['abilityGameID']==22482]
import bisect
st_ts=[e['timestamp'] for e in src]
groups=collections.defaultdict(list)
for e in bf: groups[e['timestamp']].append(e)
rows=[]
for t,l in groups.items():
  i=bisect.bisect_right(st_ts,t)-1
  # candidate sources in [t-80,t], non-crit, pick whose unm*0.522 closest? pick by best ratio consistency later
  cands=[]
  j=i
  while j>=0 and st_ts[j]>=t-80:
    cands.append(src[j]); j-=1
  u=max(x.get('unmitigatedAmount',0) for x in l)
  best=None
  for c in cands:
    cu=c.get('unmitigatedAmount',0)
    if cu<=0: continue
    eff=cu*(2.0 if c.get('hitType')==2 else 1)
    r=u/eff
    if best is None or abs(r-0.522)<abs(best[0]-0.522): best=(r,c)
  if best: rows.append((best[0],best[1],l))
buffsets=collections.defaultdict(list)
for r,c,l in rows:
  b=set(l[0].get('buffs','').split('.'))
  key=('GM' if '193358' in b else '-', 'FF' if '441326' in b else '-', 'AR' if '13750' in b else '-')
  buffsets[key].append(r)
for k,v in sorted(buffsets.items()): print(k,len(v),'median %.3f'%st.median(v), 'p10 %.3f p90 %.3f'%(sorted(v)[len(v)//10],sorted(v)[9*len(v)//10]))
allr=[r for r,_,_ in rows]; print('all',len(allr),st.median(allr))
print('bf buffs sample', bf[100].get('buffs'))
print('versatility on bf', collections.Counter(e.get('versatility') for e in bf).most_common(5))
print('amount/unm bf', st.median([e['amount']/e['unmitigatedAmount'] for e in bf if e.get('unmitigatedAmount')]))
