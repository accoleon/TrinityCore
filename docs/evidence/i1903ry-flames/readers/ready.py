#!/usr/bin/env python3
"""ready.py FILE.sqlite STAGE.stage OTHER.sqlite: every death in a first fight with Loa Speaker Nanea: second, member, the blow, what it took in the 6 s
before, and the defensives not on cooldown then: its own, and the party's (Aura Mastery, Rallying Cry, the healer's externals). A spell counts when a member
of the specialization casts it in one of the two archives; its cooldown is the untalented one, so a talent can only make more of them ready."""
import sqlite3,sys,re,collections as C
CD={118038:('Die by the Sword',120),202168:('Impending Victory',25),1966:('Feint',15),31224:('Cloak of Shadows',120),5277:('Evasion',120),185311:('Crimson Vial',30),108271:('Astral Shift',120),
 498:('Divine Protection',60),642:('Divine Shield',300),22812:('Barkskin',60),61336:('Survival Instincts',180),235450:('Prismatic Barrier',25),45438:('Ice Block',240),55342:('Mirror Image',120),
 342245:('Alter Time',60),19236:('Desperate Prayer',90),586:('Fade',30),48707:('Anti-Magic Shell',60),235313:('Blazing Barrier',25),11426:('Ice Barrier',25)}
PARTY={31821:('Aura Mastery',180),97462:('Rallying Cry',180),6940:('Blessing of Sacrifice',120),633:('Lay on Hands',600),64843:('Divine Hymn',180),47788:('Guardian Spirit',180),51052:('Anti-Magic Zone',120),98008:('Spirit Link Totem',180),108280:('Healing Tide Totem',180)}
ALL=CD|PARTY
op=lambda f:sqlite3.connect(f'file:{f}?mode=ro',uri=True)
Q="select e.instance_id,e.t,m.name,m.spec,json_extract(e.payload,'$.spell') from event_row e join keystone_run k on k.instance_id=e.instance_id and k.run_id=e.run_id join keystone_member m on m.keystone_run=k.id and m.guid=e.guid where e.feature='rotation' and e.type='cast' and json_extract(e.payload,'$.spell') in (%s) order by e.t"%','.join(map(str,ALL))
d=op(sys.argv[1]); d.text_factory=lambda b:b.decode('utf8','replace')
casts=C.defaultdict(list); known=C.defaultdict(set)
for i,t,n,s,sp in d.execute(Q): casts[n].append((t,sp)); known[s].add(sp)
for i,t,n,s,sp in op(sys.argv[3]).execute(Q): known[s].add(sp)
STAGE=C.defaultdict(dict)
for n,sp,sec in re.findall(r'(?m)^  cooldown (\S+) (\d+) (\d+)$',open(sys.argv[2]).read()): STAGE[n][int(sp)]=int(sec)
nm=dict(d.execute("select json_extract(payload,'$.spell'),max(json_extract(payload,'$.name')) from event_row where feature='rotation' and type='cast' group by 1").fetchall())
SP={1309931:'Volatile Flames',1247366:'Earthquake (landing)',1247367:'Earthquake (patch)',1290205:'1290205',0:'melee'}
def ready(n,s,t,s0,which):
    out=[]
    for sp in sorted(known[s]&set(which)):
        last=[u for u,x in casts[n] if x==sp and u<t]; back=(last[-1]+ALL[sp][1]*1000) if last else s0+STAGE[n].get(sp,0)*1000
        if back<=t: out.append(ALL[sp][0])
    return out
for k,i,s0,rt in d.execute('select id,instance_id,started_ms,route from keystone_run order by instance_id').fetchall():
    mem={g:(n,s) for g,n,s in d.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
    b,e=d.execute('select begin_ms,end_ms from creature_combat join unit on unit.id=unit where creature_combat.instance_id=? and entry=244889 order by begin_ms',(i,)).fetchone()
    first,=d.execute('select min(t) from member_sample where instance_id=?',(i,)).fetchone()
    D=d.execute('select t,guid,spell from damage_taken where instance_id=? and killed=1 and t between ? and ? order by t',(i,b,e+3000)).fetchall()
    print(f'== {i} {rt}: her fight {(b-s0)/1e3:.0f} to {(e-s0)/1e3:.0f} s, {len(D)} deaths')
    for t,g,sp in D:
        n,s=mem[g]; took=C.Counter(); 
        for x,h,a,m in d.execute('select spell,health_removed,absorbed,max_hp from damage_taken where instance_id=? and guid=? and t between ? and ?',(i,g,t-6000,t)): took[SP.get(x,x)]+=100*((h or 0)+(a or 0))/(m or 1)
        print(f"  {(t-s0)/1e3:6.1f} s {n} ({s}) by {SP.get(sp,sp)}; in 6 s {', '.join('%s %.0f%%'%(x,v) for x,v in took.most_common(3))}; own ready: {', '.join(ready(n,s,t,first,CD)) or 'none'}; party ready: {', '.join(m+' '+r for m,q in mem.values() if m!=n for r in ready(m,q,t,first,PARTY)) or 'none'}")
