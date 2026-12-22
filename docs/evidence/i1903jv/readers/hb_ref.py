from ref import *
H=3; ca=[e for e in ev("Casts") if e['sourceID']==H and e['type']=='cast']; hl=[e for e in ev("Healing") if e['targetID']==H]; tk=[e for e in ev("DamageTaken") if e['targetID']==H]
def cost(e): return next((r.get('cost',0) or 0 for r in e.get('classResources',[]) if r['type']==0),0)
for d in tk:
    if d['abilityGameID'] not in(1235125,1234681) or d.get('tick'): continue
    t=d['s']; M=1146e3
    hh=[sum(e['amount'] for e in hl if t+2*k<=e['s']<t+2*k+2 and e['type']=='heal')/M*100 for k in range(5)]
    print(f"{t:.1f} hit {100*d['amount']/M:.0f}% abs {100*(d.get('absorbed') or 0)/M:.0f} bleed {sum(e['amount'] for e in tk if t<e['s']<t+10.5 and e['abilityGameID']==d['abilityGameID'] and e.get('tick'))/M*100:.0f}% healed/2s {' '.join('%.0f'%x for x in hh)} | "+' '.join(f"{ab[e['abilityGameID']]}{'' if cost(e) else '(0)'}@{e['s']-t:.1f}" for e in ca if t-6<=e['s']<=t+8))
print('own CH',[(round(e['s'],1)) for e in ca if e['abilityGameID']==1064 and cost(e)])
sup=[(round(e['s'],1),pl[e['targetID']]['spec'][:6],round(e.get('unmitigatedAmount',0)/1e3),round(((e.get('amount',0) or 0)+(e.get('absorbed',0) or 0))/1e3),round((e.get('absorbed',0) or 0)/1e3)) for e in ev('DamageTaken') if e['abilityGameID']==1234734]
print(sup)
print({k:len([e for e in ev('DamageTaken') if e['abilityGameID']==k]) for k in (1234846,1245593,1235405,1235129)})
print('spores',collections.Counter(pl[e['targetID']]['spec'][:6] for e in ev('DamageTaken') if e['abilityGameID']==1234846))
print('spores applied',[(round(e['s'],1),pl[e['targetID']]['spec'][:6]) for e in ev('Debuffs') if e.get('abilityGameID')==1234846 and 'apply' in e['type']])
