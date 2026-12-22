from ref import *
S=1234846
rows=[(round(e['s'],1),e['type'],pl.get(e['targetID'],{}).get('spec','?')[:6],'st%s'%e.get('stack','')) for e in ev('Debuffs') if e.get('abilityGameID')==S]
print(rows)
print([(round(e['s'],1),pl[e['targetID']]['spec'][:6],round((e.get('unmitigatedAmount') or 0)/1e3),round(((e.get('amount') or 0)+(e.get('absorbed') or 0))/1e3)) for e in ev('DamageTaken') if e['abilityGameID']==S])
for k in('Dispels',):
    try: print([(round(e['s'],1),ab[e['abilityGameID']],pl.get(e['targetID'],{}).get('spec','?')[:6],ab.get(e.get('extraAbilityGameID'))) for e in ev(k)])
    except BaseException as x: print(k,repr(x)[:200])
for a,p in pl.items():
    print(p['spec'],[(round(e['s'],1),ab[e['abilityGameID']]) for e in ev('Casts') if e['sourceID']==a and e['type']=='cast' and any(w in ab[e['abilityGameID']] for w in('Detox','Potion','Cleans','Purify','Revival','Vivify','Health','Regrowth','Rally','Victory','Crimson','Frenzied','Barkskin','Survival','Feint','Cloak','Evasion','Die by','Defensive','Ignore','Spell Refl','Dampen','Fortify','Diffuse','Bear','Remove Corr'))])
