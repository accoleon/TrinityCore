import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903ek/tree/docs/evidence/i1903ek')
import boss,collections,sqlite3
boss.SP=boss.mc.Spells(db2=True)
ref=boss.mc.resolve_ref('26582959',boss.cache)
actors,ab=ref.master(); boss.SP.names.update(ab)
pl=ref.players()
A=collections.defaultdict(collections.Counter);N=collections.Counter()
W=[(p['fight_start_s'],p['fight_end_s']) for p in ref.record['pulls']]
for lo,hi in W:
    for e in ref.events('DamageDone','Friendlies',lo,hi):
        s=e.get('sourceID')
        if s in pl and e['type']=='damage' and not e.get('tick') and 'buffs' in e:
            N[s]+=1
            for b in set(e['buffs'].split('.')):
                if b: A[s][int(b)]+=1
print(N)
c=sqlite3.connect('file:/home/accoleon/wowmidnight-runtime/cache/telemetry-zst/788ee8e758bbcab7/bots-events-final-w5.sqlite?mode=ro&immutable=1',uri=True)
for s,p in pl.items():
    sid={'Monk-Brewmaster':268,'Druid-Feral':103,'Shaman-Restoration':264,'Warrior-Arms':71,'Rogue-Outlaw':260}[p['spec']]
    T=c.execute("select sum(present_ms) from encounter_player where spec=? and encounter>26",(sid,)).fetchone()[0]
    # alive time
    al=0
    for e,g,pm in c.execute("select encounter,guid,present_ms from encounter_player where spec=? and encounter>26",(sid,)).fetchall():
        n=c.execute("select opened_ms,ended_ms from encounter where id=?",(e,)).fetchone()
        d=c.execute("select min(t_ms) from encounter_death where encounter=? and guid=?",(e,g)).fetchone()[0]
        al+=(min(d,n[1]) if d else n[1])-n[0]
    O={a:(u/al*100,ap) for a,u,ap in c.execute("select a.spell,sum(a.uptime_ms),sum(a.applications) from encounter_aura a join encounter_player p on p.encounter=a.encounter and p.guid=a.guid where p.spec=? and a.encounter>26 group by 1",(sid,))}
    print('\n##',p['spec'],'ref hits',N[s],'ours alive s',al//1000)
    for b,n in A[s].most_common():
        if n/N[s]>.03: print(f"  {b:8d} {boss.SP.name(b)[:32]:32s} ref {100*n/N[s]:5.1f}  ours {O.get(b,(0,0))[0]:6.1f} ({O.get(b,(0,0))[1]})")
    print('  ours only:',[(b,boss.SP.name(b),round(v[0])) for b,v in sorted(O.items(),key=lambda q:-q[1][0]) if b not in A[s] and v[0]>4][:30])
