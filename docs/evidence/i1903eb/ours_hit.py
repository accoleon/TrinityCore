import sqlite3,json,collections,statistics as st,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
seen=set();ag=collections.defaultdict(list);ex={}
nm=dict(c.execute('select guid,name from bot'))
for run in map(int,sys.argv[2:]):
  for e,o in c.execute('select id,opened_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms',(run,)).fetchall():
    pl=dict(c.execute('select guid,spec from encounter_player where encounter=?',(e,)));p=(run,nm[next(iter(pl))][-2:])
    if p in seen: continue
    seen.add(p)
    for g,t,x in c.execute(f"select guid,t,payload from event where run_id=? and guid in({','.join(map(str,pl))}) and type='taken' and t between ? and ? and payload like '%\"spell\":1234681,%'",(run,o+40000,o+58000)):
        x=json.loads(x)
        if x['kind']!='spell': continue
        ag[pl[g]].append(x); ex[pl[g]]=x
for s,r in ag.items():
    print(s,len(r),{k:round(st.median(float(x.get(k) or 0) for x in r),4) for k in('original','clean','absorbed','damage_mult','vers_dr','armor','max_hp','health_mult','health_removed')}); print('   ',collections.Counter(x.get('taken_auras','-') for x in r).most_common(3))
print(json.dumps(ex[71]))
