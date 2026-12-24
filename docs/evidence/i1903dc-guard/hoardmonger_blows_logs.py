import pickle,collections as C,statistics as S
L=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nu/logs.pkl','rb'))
print(len(L),L[0].keys()); 
for r in L: print(r['run'],r.get('dur'),{g:s for g,s in r['spec'].items()}, {k:len(v) for k,v in r.items() if hasattr(v,'__len__')})
print(L[0]['taken'][0]); print(L[0]['cast'][0]); 
for r in L:
    print('== log',r['run'])
    B=C.defaultdict(dict); last=0; w=None
    T=sorted(r['taken'],key=lambda e:e['t'])
    two=C.defaultdict(list); tick=C.Counter()
    for e in T:
        g=e['targetID']
        if g not in r['spec'] or e['type']!='damage': continue
        a=e['abilityGameID']; mx=e.get('maxHitPoints') or 1
        full=e['amount']+e.get('absorbed',0)
        if a in(1234681,1235125) and not e.get('tick'):
            if w is None or e['t']-w>20: w=e['t']
            if g not in B[w]: B[w][g]=((e['hitPoints']+e['amount'])/mx*100 if e.get('hitPoints') is not None else -1, full/mx*100, e.get('unmitigatedAmount',0)//1000,e.get('buffs',''))
        if a==1234734: two[g].append((e['t'],full/mx*100,((e.get('hitPoints') or 0)+e['amount'])/mx*100,e.get('buffs','')))
        if a==1234846: tick[r['spec'][g]]+=1
    for t in B: print(f"  {t:6.1f}",{r['spec'][g][:5]:f"hp{x[0]:.0f} blow{x[1]:.0f} u{x[2]}" for g,x in B[t].items()})
    print('  supplies',sum(map(len,two.values())),{r['spec'][g][:5]:len(v) for g,v in two.items()},'ticks',dict(tick))
    for g,v in two.items():
        for a,b in zip(v,v[1:]):
            if b[0]-a[0]<9: print(f"   two {r['spec'][g][:5]} {a[0]:.1f}+{b[0]-a[0]:.1f} dmg {a[1]:.0f} {b[1]:.0f} hp {a[2]:.0f} {b[2]:.0f}")
