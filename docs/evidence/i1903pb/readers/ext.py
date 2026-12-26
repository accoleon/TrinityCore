"""Every event of the players of one logged key: ext.py OUT.json RUN..."""
import json,sys
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pb/tree/docs/evidence/i1903al')
import wcl, recon
w=wcl.GuardedWcl(recon.CACHE,offline=False,reserve=300,wait=False,log=lambda m:print(m,file=sys.stderr))
out={}
for run in sys.argv[2:]:
    d=json.load(open(f'/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/{run}.json')); s=json.dumps(d)
    import re
    L=d.get('warcraft_logs') or d.get('wcl') or d.get('log') or {}
    code,fight=L['report'],L['fight']
    q='{ reportData { report(code: "%s") { fights(fightIDs: [%s]) { id keystoneLevel startTime endTime friendlyPlayers } masterData { actors { id gameID name type subType petOwner } } playerDetails(fightIDs: [%s]) } } }'%(code,fight,fight)
    r=w.query(q)['reportData']['report']; f=r['fights'][0]; e=f['endTime']
    g=lambda t,h,res=False,x='':recon.events(w,code,fight,t,h,resources=res,extra=x,end=e)
    out[run]=dict(meta=r,code=code,fight=fight,level=f['keystoneLevel'],t0=f['startTime'],
      taken=g('DamageTaken','Friendlies',True),dispels=g('Dispels','Friendlies'),casts=g('Casts','Friendlies',True),ints=g('Interrupts','Friendlies'),
      debuffs=g('Debuffs','Friendlies'),ebuffs=g('Buffs','Enemies'),ecasts=g('Casts','Enemies',True),deaths=g('Deaths','Friendlies'),edebuffs=g('Debuffs','Enemies'),edeaths=g('Deaths','Enemies'))
    print(run,code,fight,{k:len(v) for k,v in out[run].items() if isinstance(v,list)},flush=True)
json.dump(out,open(sys.argv[1],'w'))
print(w.snap)
