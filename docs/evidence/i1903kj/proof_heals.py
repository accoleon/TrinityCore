import sqlite3,json,sys,collections
c=sqlite3.connect("file:/home/accoleon/wowmidnight/stacks/active/i1903kj/logs/worldserver/bots-events.sqlite?mode=ro",uri=True)
N={447415:'Anc Healing Surge',447433:'Anc Chain Heal',1223391:'Anc Healing Wave',444490:'Hydrobubble',207778:'Downpour',1064:'Chain Heal',77472:'Healing Wave',61295:'Riptide',73685:'Unleash Life',462603:'Downpour cast',73920:'Healing Rain',444995:'Surging Totem'}
run=c.execute("select max(run_id) from run").fetchone()[0]
ex=c.execute("select payload from event where run_id=? and feature='heal' and type='done' limit 1",(run,)).fetchone(); print(ex[0][:500])
for s in 'abcd':
    C=collections.Counter();T=collections.Counter();K=collections.Counter()
    for f,t,p in c.execute("select feature,type,payload from event e join bot b using(guid) where b.name=? and run_id=? and e.subsystem='Combat'",('Kukokarn'+s,run)):
        p=json.loads(p)
        if f=='heal' and t=='done': C[p.get('spell')]+=1; T[p.get('spell')]+=p.get('amount',0)+p.get('overheal',0)
        elif f in('proc','summon'): K[(f,t,p.get('talent'),p.get('spell'),p.get('result'),p.get('value') if p.get('talent') in(382039,462486,462603) else None)]+=1
        elif f=='rotation' and t=='cast': K[('cast',p.get('spell'))]+=1
    print(s,{N.get(k,k):(v,round(T[k]/v)) for k,v in C.most_common(18)}); print('   ',sorted(K.items(),key=str))
