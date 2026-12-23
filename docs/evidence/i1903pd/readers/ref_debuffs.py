import sys,collections as C,json,pickle
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/readers')
import extract as X
from pathlib import Path
m=X.mod(); R='22980036 26019547 26582959 26968381 26976463 27177711 27217303 27263458 27596246 27681167 27700909'.split()
cache=m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"));out={}
for rid in R:
    r=m.resolve_ref(rid,cache); off=-(r.record["clock"]["fight_start_minus_run_start_s"]); pl=r.players(); f=lambda e:round(r.fs(e['timestamp'])-off,2)
    d=[[f(e),pl[e['targetID']]['spec'].split('-')[1],e['abilityGameID'],e['type']] for e in r.events('Debuffs',check=False) if e.get('abilityGameID') in(1233904,1252825,1309964) and e.get('targetID') in pl]
    dt=[[f(e),pl[e['targetID']]['spec'].split('-')[1],e['abilityGameID'],e.get('unmitigatedAmount'),e.get('amount',0),e.get('absorbed',0),e.get('mitigated',0),e.get('hitType')] for e in r.events('DamageTaken',check=False) if e.get('abilityGameID') in(1252825,1309964) and e.get('targetID') in pl]
    out[rid]=dict(deb=d,dmg=dt,spans=[(round(r.fs(a)-off),round(r.fs(min(b,r.end_ms or b))-off)) for n,fl,a,b in r._event_pages('Debuffs','Friendlies',True)])
    on={}
    iv=[]
    for t,w,s,ty in d:
        if ty=='applydebuff': on[w,s]=t
        elif ty=='removedebuff' and (w,s) in on: iv.append((on.pop((w,s)),t,w,s))
    w=sorted(x for x in iv if x[3]==1252825)
    print(rid,'winds:',[(x[0],round(x[1]-x[0],1),x[2][:5]) for x in w])
    out[rid]['iv']=iv+[(t,t+999,w,s) for (w,s),t in on.items()]
pickle.dump(out,open('/tmp/ref2.pkl','wb'))
