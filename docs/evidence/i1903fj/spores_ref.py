import json,collections
Ks=[k for k in json.load(open('kills.json')) if k['level']>=21]
for K in Ks:
  pl=K['players']; ab=K['abilities']; name=lambda a: ab.get(str(a),str(a))
  full=K['run']==26582959
  T=[e for e in K['taken'] if e['abilityGameID']==1234846 and str(e['targetID']) in pl]
  # chains: per target ticks with gaps <2.6 s
  by=collections.defaultdict(list)
  for e in T: by[str(e['targetID'])].append(e)
  tot=0; print('==',K['run'],K['level'])
  allc=[]
  for i,v in by.items():
    v.sort(key=lambda e:e['t']); ch=[[v[0]]]
    for a,b in zip(v,v[1:]):
      if b['t']-a['t']>2.7: ch.append([b])
      else: ch[-1].append(b)
    allc+= [(c[0]['t'],pl[i],[(round(e['t']-c[0]['t'],1),round((e.get('unmitigatedAmount') or 0)/1e3),1 if e.get('tick') else 0) for e in c]) for c in ch]
  allc.sort()
  if full:
    for c in allc: print(c)
  print('ticks',len(T),'chains',len(allc))
  disp=[(e['t'],pl.get(str(e['sourceID'])),name(e['abilityGameID']),pl.get(str(e.get('targetID')))) for e in K['pcasts'] if e['type']=='cast' and any(x in name(e['abilityGameID']) for x in ('Poison Cleansing','Detox','Remove Corr','Cleanse','Cloak','Dispel','Purify Dis'))]
  print(disp)
