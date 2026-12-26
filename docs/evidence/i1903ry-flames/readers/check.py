#!/usr/bin/env python3
"""check.py FILE.sqlite LOG.pkl...: the first fight with Loa Speaker Nanea of every party beside the logs: won, deaths, the strikes of 20 percent and more of a
member's health (hits within half a second together) reported 1.5 s or longer before, presses of defensives a fight by specialization, damage before reductions a
member and strike by ability."""
import sqlite3,pickle,sys,json,collections as C,statistics as S
AB={1309931:'Volatile Flames',1247366:'Earthquake landing',1247367:'Earthquake patch',1246825:'Searing Magma'}
PR={118038:'Die by the Sword',1966:'Feint',31224:'Cloak of Shadows',5277:'Evasion',185311:'Crimson Vial',108271:'Astral Shift',498:'Divine Protection',642:'Divine Shield',22812:'Barkskin',
 61336:'Survival Instincts',235450:'Prismatic Barrier',55342:'Mirror Image',19236:'Desperate Prayer',586:'Fade',48707:'Anti-Magic Shell',31821:'Aura Mastery',97462:'Rallying Cry',64843:'Divine Hymn',
 97463:'Rallying Cry',633:'Lay on Hands',6940:'Blessing of Sacrifice',47788:'Guardian Spirit',51052:'Anti-Magic Zone',47585:'Dispersion',108280:'Healing Tide Totem',98008:'Spirit Link Totem',104773:'Unresolving Resolve',115203:'Fortifying Brew'}
GROUP={'Aura Mastery','Rallying Cry','Divine Hymn','Anti-Magic Zone','Healing Tide Totem','Spirit Link Totem'}
LP=C.defaultdict(list); LD=C.defaultdict(list)
for f in sys.argv[2:]:
    d=pickle.load(open(f,'rb')); T=d['T']; pl=d['pl']; act=d['act']; fs=lambda e:(e['timestamp']-d['zero'])/1000
    na=[fs(e) for e in T['DamageDone','Friendlies'] if (act.get(e.get('targetID')) or {}).get('gameID')==244889]; a,b=min(na),max(na)
    n=C.Counter((e['sourceID'],PR[e['abilityGameID']]) for e in T['Casts','Friendlies'] if e['type']=='cast' and e.get('abilityGameID') in PR and e.get('sourceID') in pl and a-2<=fs(e)<=b)
    for i,p in pl.items(): LP[p['spec'].replace('-',' ').lower()].append({s:c for (j,s),c in n.items() if j==i}|{'_s':b-a})
    for e in T['DamageTaken','Friendlies']:
        if e.get('abilityGameID') in AB and e.get('targetID') in pl and (e.get('maxHitPoints') or 0)>1000: LD[AB[e['abilityGameID']]].append(100*(e.get('unmitigatedAmount') or 0)/e['maxHitPoints'])
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); c.text_factory=lambda b:b.decode('utf8','replace')
WP=C.defaultdict(list); WD=C.defaultdict(list); seen=C.Counter(); by=C.defaultdict(C.Counter); won=clean=0
SN={71:'warrior arms',261:'rogue subtlety',260:'rogue outlaw',263:'shaman enhancement',65:'paladin holy',257:'priest holy',104:'druid guardian',62:'mage arcane',266:'warlock demonology',268:'monk brewmaster',250:'deathknight blood',103:'druid feral',264:'shaman restoration',262:'shaman elemental'}
EXT={6940,47788,633}
for k,i,s0,rt,lv in c.execute('select id,instance_id,started_ms,route,level from keystone_run order by instance_id').fetchall():
    f=c.execute('select begin_ms,end_ms,end_by,end_hp from creature_combat join unit on unit.id=unit where creature_combat.instance_id=? and entry=244889 order by begin_ms',(i,)).fetchone()
    if not f: print(i,rt,'no fight'); continue
    b,e,why,hp=f; mem={g:(n,SN.get(s,str(s))) for g,n,s in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
    dead=c.execute('select count(*) from damage_taken where instance_id=? and killed=1 and t between ? and ?',(i,b,e+1000)).fetchone()[0]
    w=why in('yielded','killed','died'); won+=w; clean+=w and not dead
    H=C.defaultdict(list)
    for t,g,sp,o,h,a,m in c.execute('select t,guid,spell,original,health_removed,absorbed,max_hp from damage_taken where instance_id=? and t between ? and ? and spell in(%s)'%','.join(map(str,AB)),(i,b,e)):
        WD[AB[sp]].append(100*o/m); H[g].append((t,100*((h or 0)+(a or 0))/m,AB[sp]))
    A=C.defaultdict(list)
    for t,g,p in c.execute("select t,guid,payload from event_row where instance_id=? and type in('burn_ahead','carried_ahead') and t between ? and ?",(i,b-8000,e)): A[g].append((t,t+json.loads(p)['lands_in_ms']))
    n1=n0=0
    for g,v in H.items():
        v.sort(); G=[]
        for h in v:
            if G and h[0]-G[-1][0][0]<=500: G[-1].append(h)
            else: G.append([h])
        for x in G:
            if sum(h[1] for h in x)<20: continue
            ok=any(t<=x[0][0]-1500 and abs(l-x[0][0])<=700 for t,l in A[g]); n0+=1; n1+=ok
            by[max(x,key=lambda h:h[1])[2]][ok]+=1
    seen[1]+=n1; seen[0]+=n0
    pr=C.Counter(); own=C.defaultdict(list)
    for t,g,sp in c.execute('select t,guid,spell from member_aura where instance_id=? and what=0 and (caster is null or caster=guid) and t between ? and ? and spell in(%s)'%','.join(map(str,set(PR)-EXT-{97462})),(i,b-2000,e)): own[g,PR[sp]].append(t)
    for (g,q),v in own.items():
        if q not in GROUP: pr[g,q]=len(v)
    for g,q,n in c.execute("select guid,json_extract(payload,'$.spell'),count(*) from event_row where instance_id=? and feature in('rotation','controller') and type in('cast','order') and (type='cast' or json_extract(payload,'$.state')='fired') and t between ? and ? and json_extract(payload,'$.spell') in(31821,97462,64843,51052,108280,98008) group by 1,2",(i,b-2000,e)):
        if g in mem: pr[g,PR[q]]=max(pr[g,PR[q]],1)
    for t,g,p in c.execute("select t,guid,payload from event_row where instance_id=? and type='external_cast' and t between ? and ?",(i,b-2000,e)):
        if (sp:=json.loads(p)['spell']) in PR: pr[g,PR[sp]]+=1
    for g,(n,s) in mem.items(): WP[s].append({q:v for (h,q),v in pr.items() if h==g}|{'_s':(e-b)/1e3})
    print(f'{i:3} {rt} +{lv}: {(e-b)/1e3:.0f} s, {"won" if w else "lost"}, {dead} deaths, strikes of 20 percent ahead {n1} of {n0}, group cooldowns {[(mem[g][1],q,v) for (g,q),v in pr.items() if q in GROUP]}')
print(f'\nfirst tries won {won}, without a death {clean}; ahead {seen[1]} of {seen[0]} = {seen[1]/max(1,seen[0]):.2f}', {a:f'{v[True]} of {v[True]+v[False]}' for a,v in by.items()})
print('\npresses a 100 s of her fight, wave / logs')
for s in WP:
    sp=sorted({q for r in WP[s]+LP[s] for q in r if q!='_s'}); 
    rate=lambda R,q=None:100*sum(sum(v for x,v in r.items() if x!='_s' and (q is None or x==q)) for r in R)/max(1,sum(r['_s'] for r in R))
    lo=rate(LP[s]) if LP[s] else 0
    print(f'  {s}: all {rate(WP[s]):.2f} / {lo:.2f}'+(f' = {rate(WP[s])/lo:.2f}' if lo else '')+'; '+', '.join(f'{q} {rate(WP[s],q):.2f}/{rate(LP[s],q):.2f}' for q in sp))
print('\ndamage before reductions, percent of maximum health a member and strike, median wave / logs')
for a in AB.values():
    if WD[a] and LD[a]: print(f'  {a}: {S.median(WD[a]):.1f} / {S.median(LD[a]):.1f} = {S.median(WD[a])/S.median(LD[a]):.2f} ({len(WD[a])}, {len(LD[a])})')
