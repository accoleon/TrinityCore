from common import *
# the snow's Matriarchs: Mother's Wrath stacks gained, Shivs on her, tank swings taken over 1M, tank's health, until the tank's death or 100 s
sp=mc.Spells()
for a in sys.argv[1:]:
    rn=int(a)
    for k in keys(LIVE,rn):
        if not k.snow: continue
        tk=[g for g,(x,r) in k.members.items() if r=='tank'][0]; e=k.snow+100000
        d=k.q("select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?",rn,tk,k.snow,e)[0][0]
        y=k.q("select count(*) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=241809 and begin_ms between ? and ?",rn,k.inst,k.snow-2000,e)[0][0]
        ye=[round((t-k.snow)/1000) for t, in k.q("select end_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=241809 and begin_ms between ? and ? and end_ms<? order by 1",rn,k.inst,k.snow-2000,e,e+20000)]
        m=[(round((b-k.snow)/1000),round((z-k.snow)/1000) if z else None) for b,z in k.q("select begin_ms,end_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=241808 and begin_ms between ? and ? order by 1",rn,k.inst,k.snow-2000,e)]
        n=k.q("select count(*) from creature_combat c where c.run_id=? and c.instance_id=? and begin_ms between ? and ?",rn,k.inst,k.snow-2000,(d or e))[0][0]
        s=k.q("select count(*),max(health_removed+absorbed),sum(health_removed+absorbed) from damage_taken c join unit u on u.id=c.source where c.run_id=? and c.instance_id=? and c.guid=? and u.entry=241808 and (c.spell=0 or c.spell is null) and t between ? and ?",rn,k.inst,tk,k.snow,(d or e))[0]
        tot=k.q("select sum(health_removed+absorbed) from damage_taken where run_id=? and instance_id=? and guid=? and t between ? and ?",rn,k.inst,tk,k.snow,(d or e))[0][0]
        shv=[(k.members[g][0][:4],round((t-k.snow)/1000)) for t,g in k.q("select t,caster from damage_done where run_id=? and instance_id=? and spell=5938 and t between ? and ? order by t",rn,k.inst,k.snow,e)] if 'caster' in [c[1] for c in k.q("pragma table_info(damage_done)")] else '?'
        print(rn,k.suf,'tank died +%s'%(round((d-k.snow)/1000) if d else '-'),'fought',n,'Yearlings',y,'dead at',ye,'Matriarchs',m,'swings %d max %.1fM of the tank\'s %.0f M: %.0f %%'%(s[0],(s[1] or 0)/1e6,(tot or 0)/1e6,100*(s[2] or 0)/max(1,tot or 1)),'Shiv',shv)
