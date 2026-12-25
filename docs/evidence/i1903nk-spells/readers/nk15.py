from split import *
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
r=M.resolve_ref("24460440",cache); r=r[0] if isinstance(r,tuple) else r
R=refside("24460440",hi=1255); m=next(x for x,s in R['members'].items() if s=='Warlock-Demonology'); a=stack0(R['hits'])
o=[(round(r.fs(e['timestamp'])-a,1),e['type'],e.get('stack')) for e in r.events("Buffs","Friendlies",-8,1255) if e.get('targetID')==m and e['abilityGameID']==1281559]
print('log hellbent',len(o),o[:80])
import sqlite3
db=sqlite3.connect("/tmp/ng/new.sqlite"); new=pickle.load(open("/tmp/ng/new.pk","rb"))
for o in new:
    m=[x for x,s in o['members'].items() if s=='Warlock-Demonology']
    if not m: continue
    S=o['start'];a=stack0(o['hits'])
    print(o['label'],[(round((t-S)/1000-a),st) for t,st in db.execute("select t,stacks from member_aura where run_id=? and guid=? and spell=1281559 and t between ? and ? order by t",(o['run'],m[0],S-30000,S+(a+60)*1000))][::6]); break
