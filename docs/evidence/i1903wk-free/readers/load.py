"""load.py: reads every stored log of logs.json from 45 s before the Avatar of Determination's first blow to Sentinel of Winter's pull into the work folder's log-RUN.pkl."""
import base,json,pathlib,sys
m=base.MC();c=m.WclCache(pathlib.Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'))
for run,v in json.load(open('logs.json')).items():
    r=m.resolve_ref(run,c);A,_=r.master();ids={a for a,x in A.items() if x.get('gameID')==241869}
    t=[r.fs(e['timestamp']) for e in r.events('DamageDone','Friendlies',v[2]-330,v[2],check=False) if e['type']=='damage' and e.get('targetID') in ids]
    S=base.log(run,min(t)-45,v[2]+30);print(run,v[0],round(min(t)),round(max(t)),round(v[2]),{k:len(x) for k,x in S.items() if isinstance(x,(list,dict))},sorted(p[1] for p in S['members'].values()))
