"""check.py DB [CUT]: per key to second CUT (default 420): the joins of the patrolling Spirit of Hunger 11000565 before second 260 (one per
stretch of 10 s), the unpulled creatures whose first target is a unit a member put down or called, the totem casts a minute, the deaths, the
wipes and the rows of the changed rules."""
import sqlite3,sys,json,collections
sys.dont_write_bytecode=True
from ours import read
db=sys.argv[1]; CUT=float(sys.argv[2]) if len(sys.argv)>2 else 420
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
SP={104:'Guardian',268:'Brewmaster',250:'Blood',257:'HolyPriest',65:'HolyPaladin',264:'RestoShaman',71:'Arms',62:'Arcane',261:'Subtlety',262:'Elemental',263:'Enhancement',266:'Demonology',265:'Affliction',267:'Destruction'}
TOTEM={5394:'Healing Stream',108280:'Healing Tide',1267068:'Stormstream',192058:'Capacitor',98008:'Spirit Link',444995:'Surging',192077:'Wind Rush'}
E=collections.defaultdict(list)
for r in read(db):
    if r['s']<=CUT: E[r['key']].append(r)
tot=collections.Counter()
for k,run,inst,st,level,route in c.execute('select id,run_id,instance_id,started_ms,level,route from keystone_run order by route,id').fetchall():
    M={g:(n,s) for g,n,s in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}; gs=','.join(map(str,M))
    lab=next(iter(M.values()))[0][-2:]
    joins=[]
    for r in E[k]:
        if r['spawn']==11000565 and r['s']<260 and (not joins or r['s']-joins[-1][0]>10): joins.append((r['s'],r['target'],r['near'][:1],[(b,SP.get(s,s),sp) for b,s,sp in r['blow'][:1]]))
    summons=[]
    for r in E[k]:
        t=r['target']
        # the first target is not a member: a totem, an image, a guardian or a pet, before a member struck the creature
        if t and t[1] and t[1][1]!='Player' and not any(b<=0 for b,_,_ in r['blow']): summons.append((r['s'],r['spawn'],r['name'],t[1][0]))
    n=collections.Counter()
    for t,p in c.execute(f"select t,payload from event_row where run_id=? and guid in ({gs}) and type in ('cast_verified','cast_unverified') and t between ? and ?",(run,st,st+CUT*1000)):
        s=json.loads(p).get('spell')
        # a landed cast: verified by its effect, or one that shows none (a totem); every other reason is a cast that did not land
        j=json.loads(p); why=j.get('why') or ''
        if why and not why.startswith('no observable effect'): continue
        if s in TOTEM: n[TOTEM[s]]+=1
    d=[(round((t-st)/1000,1),SP.get(M[g][1],M[g][1])) for t,g in c.execute(f"select t,guid from event_row where run_id=? and guid in ({gs}) and type='died' and t between ? and ? order by t",(run,st,st+CUT*1000))]
    ev=collections.Counter()
    for t,ty,p in c.execute(f"select t,type,payload from event_row where run_id=? and guid in ({gs}) and type in ('patrol_round','step') and t between ? and ?",(run,st,st+CUT*1000)):
        if ty=='patrol_round': ev['round '+str(json.loads(p).get('result'))]+=1
    for t,p in c.execute(f"select t,payload from event_row where run_id=? and guid in ({gs}) and feature='way' and t between ? and ?",(run,st,st+CUT*1000)): ev['way '+str(json.loads(p).get('result'))]+=1
    print(f"{lab} key {k} {route} +{level} | joins {joins} | first target a summon {summons} | totems a minute {sum(n.values())/CUT*60:.2f} {dict(n)} | deaths {d} | {dict(ev)}")
