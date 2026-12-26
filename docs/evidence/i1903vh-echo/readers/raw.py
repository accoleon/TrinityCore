"""raw.py logs.pkl DIR...: hits before reductions at +21, log 22980036 beside ours (damage_taken.original): the spells both have."""
import pickle,sqlite3,collections as C,sys
D=pickle.load(open(sys.argv[1],'rb')); r=next(v for k,v in D.items() if '22980036' in str(k)); L=C.defaultdict(list)
for e in r['ev']['DamageTaken','Friendlies']:
    if e.get('unmitigatedAmount') and e.get('targetID') in r['pl']: L[e['abilityGameID']].append(e['unmitigatedAmount'])
O=C.defaultdict(list)
for d in sys.argv[2:]:
    c=sqlite3.connect(f'file:{d}/set.sqlite?mode=ro',uri=True)
    for s,o in c.execute("select spell,original from damage_taken where original>0"): O[s or 1].append(o)
q=lambda v,p: sorted(v)[int(p*(len(v)-1))]
for s in sorted(L,key=lambda s:-len(L[s])):
    if len(L[s])>4 and len(O.get(s,[]))>4: print(s,'log n %d p50 %.0f p90 %.0f max %.0f | ours n %d p50 %.0f p90 %.0f max %.0f | p50 ratio %.2f, p90 %.2f'%(len(L[s]),q(L[s],.5),q(L[s],.9),max(L[s]),len(O[s]),q(O[s],.5),q(O[s],.9),max(O[s]),q(O[s],.5)/q(L[s],.5),q(O[s],.9)/q(L[s],.9)))
