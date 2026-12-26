from base import *
LONG={'Fortifying Brew','Survival Instincts','Barkskin','Icebound Fortitude','Vampiric Blood','Guardian of Ancient Kings','Ardent Defender','Divine Shield','Metamorphosis','Fiery Brand','Shield Wall','Last Stand','Celestial Infusion','Concentrated Silvermoon Health Potion','Silvermoon Health Potion','Healthstone','Demonic Healthstone','Frenzied Regeneration','Rage of the Sleeper','Expel Harm','Lay on Hands'}
A=C.defaultdict(list); E=C.defaultdict(list); B=C.defaultdict(list); base=[]
def row(rid,g,t): return (hat(rid,g,t),loss(rid,g,t),lowafter(rid,g,t,2))
for rid,x in R.items():
    tank=next(g for g,(s,r) in x['pl'].items() if 'Blood' in s or 'Brew' in s or 'Guardian' in s or 'Protection' in s or 'Venge' in s)
    for c in x['casts']:
        t,s,n,i,tg=c; sp,ro=x['pl'][s]
        if s==tank and n in LONG: A[n if n not in('Fortifying Brew','Celestial Infusion') else n].append(row(rid,s,t))
        if n in('Lay on Hands','Blessing of Sacrifice','Ironbark','Pain Suppression','Guardian Spirit','Life Cocoon','Blessing of Protection','Blessing of Spellwarding'):
            q=tg if tg in x['pl'] else s
            who='tank' if q==tank else 'self' if q==s else 'other'
            E[n,sp,who].append((rid,round(t,1))+row(rid,q,t))
def f(v):
    h=[a[0] for a in v if a[0] is not None]; l=[a[1] for a in v]
    return 'hp '+Q(h)+' | lost in 2 s % '+Q(l)+f" | over 60% hp {sum(z>60 for z in h)}/{len(h)}, of these losing <40% in 2 s {sum(1 for a in v if a[0] and a[0]>60 and a[1]<40)}"
print('tanks, own'); [print(' ',n,f(v)) for n,v in sorted(A.items())]
print('externals'); 
for k,v in sorted(E.items()): print(' ',k,f([a[2:] for a in v])); 
for k,v in sorted(E.items()):
    if k[0]=='Lay on Hands': print(k,[(a[0],a[1],a[2] and round(a[2]),round(a[3])) for a in v])
for rid,x in R.items():
    for t,q,a,o in x['loh']: print('  LoH heal',rid,round(t,1),x['pl'].get(q,('?',))[0],'amount',a,'overheal',o,'hp',(lambda z:z and round(z))(hat(rid,q,t)))
