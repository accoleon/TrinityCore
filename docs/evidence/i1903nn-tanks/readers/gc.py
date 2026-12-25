from split import *
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
for run in("23351536","24953478","23320902"):
    r=M.resolve_ref(run,cache); r=r[0] if isinstance(r,tuple) else r; R=refside(run); m=next(g for g,s in R['members'].items() if s=="Druid-Guardian")
    ids={k for k in {e['abilityGameID'] for e in r.events("Buffs","Friendlies",-7,900)} if 'orestain' in nm(k,R['names']) or k==1301286}
    B=[(round(r.fs(e['timestamp']),1),e['type'],e.get('stack')) for e in r.events("Buffs","Friendlies",-7,900) if e['abilityGameID'] in ids]
    print(run,ids,len(B),B[:14])
