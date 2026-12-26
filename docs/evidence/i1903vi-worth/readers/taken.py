import pickle,collections as C,statistics as S
D={n:pickle.load(open(n+'.pkl','rb')) for n in('logs','uq','ul','si')}
print({(k['name'],k['level']) for k,_ in D['logs']})
ab=['Die by the Sword','Rallying Cry','Evasion','Feint','Astral Shift','Divine Protection','Aura Mastery','Icebound Fortitude','Vampiric Blood','Dancing Rune Weapon']
for sp in('warrior arms','rogue subtlety','shaman elemental','paladin holy','deathknight blood'):
    print(sp,{n:round(sum(v for k,_ in D[n] for m,v in k['taken'].items() if k['spec'].get(m)==sp)/sum(k['fight']/60 for k,_ in D[n] for s in k['spec'].values() if s==sp)) for n in D},'pct of health a fight minute')
for a in ab:
    o=[]
    for n in D:
        v=[r for _,R in D[n] for r in R if r['n']==a]
        if v: o.append(f"{n}: now {S.mean(r['now'] for r in v):.0f} best {S.mean(max(r['best'],r['now']) for r in v):.0f} share {sum(r['now'] for r in v)/sum(max(r['best'],r['now']) for r in v):.2f}")
    print(a.ljust(20),' | '.join(o))
