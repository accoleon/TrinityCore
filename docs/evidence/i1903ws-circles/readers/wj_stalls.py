"""stalls.py FILE.sqlite: the server stalls of a set's keys as mplus-run tells them, clustered by wall clock, and the deaths within their reach."""
import sys,sqlite3,datetime,importlib,collections as C
sys.dont_write_bytecode=True; sys.path.insert(0,'/home/accoleon/wowmidnight/tools/mplus-run')
import archive as A
a=A.Archive(sys.argv[1]); c=a.con
keys=a.keys({250:'DeathKnight-Blood',65:'Paladin-Holy',71:'Warrior-Arms',262:'Shaman-Elemental',261:'Rogue-Subtlety'})
ALL=[]
for k in keys:
    st=a.key_stalls(k,2000)
    for s,l in st or []: ALL.append((k.start_ms+s*1000,l,k.instance,s))
ALL.sort(); groups=[]
for x in ALL:
    if groups and x[0]-groups[-1][-1][0]<800: groups[-1].append(x)
    else: groups.append([x])
f=lambda t:datetime.datetime.fromtimestamp(t/1000).strftime('%T')
print(f"{len(ALL)} stalls (each party's counted) in {len({x[2] for x in ALL})} keys; by wall clock:")
for g in groups: print(f"  {f(g[0][0])} PST: {len(g)} parties, {min(x[1] for x in g):.1f}-{max(x[1] for x in g):.1f} s, second {min(x[3] for x in g):.0f}-{max(x[3] for x in g):.0f} of the key")
z={i:s for i,s in c.execute('select instance_id,started_ms from keystone_run')}
print('deaths:')
for t,i,g in c.execute('select t,instance_id,guid from damage_taken where killed=1 order by instance_id,t'):
    if i not in z or t<z[i]: continue
    s=(t-z[i])/1000; st=[((x[0]-z[i])/1000,x[1]) for x in ALL if x[2]==i]
    near=A.stall_before(st,s)
    prior=max((x for x in st if x[0]<=s),default=None)
    print(f"  key {i} s {s:.1f}: {'follows a stall '+str((round(near[0],1),round(near[1],1))) if near else 'no stall within the report window'}; last stall before: {'%.1f s earlier, %.1f s long'%(s-prior[0]-prior[1],prior[1]) if prior else 'none'}")
print('window constants', A.STALL_BEFORE_S, A.STALL_AFTER_S, A.STALL_MS)
