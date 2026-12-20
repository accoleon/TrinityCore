import json,collections,statistics as st,bisect
d=json.load(open('ref-hoard.json'))
ev=[e for e in d['events'] if e.get('sourceID')==5]
src=[e for e in ev if e['abilityGameID']!=22482]
bf=[e for e in ev if e['abilityGameID']==22482]
groups=collections.defaultdict(list)
for e in bf: groups[e['timestamp']].append(e)
bts=sorted(groups)
# for each source hit: is there a BF group in (t, t+80] with ratio in range?
proc=collections.Counter(); hits=collections.Counter(); ratios=collections.defaultdict(list)
used=set()
for s in src:
  a=s['abilityGameID']; hits[a]+=1
  cu=s.get('unmitigatedAmount',0)*(2.0 if s.get('hitType')==2 else 1)
  if cu<=0: continue
  i=bisect.bisect_left(bts,s['timestamp'])
  while i<len(bts) and bts[i]<=s['timestamp']+80:
    t=bts[i]
    if t not in used:
      u=max(x.get('unmitigatedAmount',0) for x in groups[t]); r=u/cu
      if 0.3<r<0.75:
        proc[a]+=1; ratios[a].append(r); used.add(t); break
    i+=1
print('groups',len(bts),'attributed',len(used))
for a,n in hits.most_common(30):
  print(a,'hits',n,'BF procs',proc[a],'%.2f'%(proc[a]/n), 'ratio med %.3f'%st.median(ratios[a]) if ratios[a] else '')
