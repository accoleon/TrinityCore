"""size.py swings.jsonl ARCHIVE...: unmitigated swing by creature, the logs against ours; share taken after mitigation by role; largest swings."""
import sys, json, sqlite3, collections, statistics as st
L=[json.loads(l) for l in open(sys.argv[1])]
E={241808:'Territorial Matriarch',244100:'Sentinel of Winter',241812:'The Hoardmonger',246404:'Nalorakk',241869:'Avatar of Determination',241872:'Frigid Mauler',245855:'Spirit of Hunger',245146:'Grizzled Warbringer',241813:'Thornclaw Gatherer',241816:'Keen-Eyed Striker',241876:'Glacial Revenant'}
def q(v,p): v=sorted(v); return v[int(p*(len(v)-1))]
med=collections.defaultdict(dict); allr=collections.defaultdict(list)
by=collections.defaultdict(list)
for x in L:
    if x['src'] in E and x['unmitigatedAmount'] and x['hitType'] in (1,): by[x['src'],x['lvl']].append(x)
# level factor: median unmitigated by level relative to +21, over creatures
lv=sorted({l for _,l in by})
F={}
for l in lv:
    r=[st.median(y['unmitigatedAmount'] for y in by[e,l])/st.median(y['unmitigatedAmount'] for y in by[e,21]) for e in E if by.get((e,l)) and by.get((e,21)) and len(by[e,l])>9 and len(by[e,21])>9]
    F[l]=st.median(r) if r else None
print('level factor to +21 (median over creatures):',' '.join(f'+{l} {F[l]:.3f}' for l in lv if F[l]))
print('hitType counts:',collections.Counter(x['hitType'] for x in L))
for e,n in E.items():
    v=[y['unmitigatedAmount']/F[l] for (s,l),r in by.items() if s==e and F.get(l) for y in r]
    allr[e]=v
    print(f"{n:24s} logs n {len(v):5d} unmitigated at +21: p1 {q(v,.01)/1e3:5.0f} median {q(v,.5)/1e3:5.0f} p99 {q(v,.99)/1e3:5.0f} max {max(v)/1e3:5.0f} K | +21 log p1 {q([y['unmitigatedAmount'] for y in by[e,21]],.01)/1e3:.0f} med {st.median([y['unmitigatedAmount'] for y in by[e,21]])/1e3:.0f} max {max([y['unmitigatedAmount'] for y in by[e,21]])/1e3:.0f}")
print('share left after mitigation, normal hits, by spec, +18 and more: median [p10 p90] n, armor')
g=collections.defaultdict(list)
for x in L:
    if x['src'] in E and x['hitType']==1 and x['unmitigatedAmount'] and x['lvl']>=18: g[x['spec']].append((1-(x['mitigated'] or 0)/x['unmitigatedAmount'],x['armor'] or 0))
for s,v in sorted(g.items()):
    a=[p for p,_ in v]; print(f"  {s:24s} {st.median(a):.2f} [{q(a,.1):.2f} {q(a,.9):.2f}] n {len(v)} armor {st.median([b for _,b in v]):.0f}")
print('avoided share by tank spec +18: ', {s:round(sum(1 for x in L if x['spec']==s and x['lvl']>=18 and x['hitType'] in (7,8,0,9))/max(1,sum(1 for x in L if x['spec']==s and x['lvl']>=18)),2) for s in {x['spec'] for x in L if x['role']=='tank'}})
for a in sys.argv[2:]:
    c=sqlite3.connect(f'file:{a}?mode=ro',uri=True); print('==',a.split('/')[-1])
    for e,n in E.items():
        for role,cond in (('tank','m.spec=250'),('other','m.spec<>250')):
            v=[r for r in c.execute(f"select original,outcome,armor from damage_taken d join unit u on u.id=d.source join keystone_member m on m.guid=d.guid where u.entry=? and d.spell=0 and {cond}",(e,))]
            w=[o for o,k,_ in v if k=='normal' and o]
            if w: print(f"  {n:24s} {role:5s} n {len(v):5d} normal {len(w):5d} original p1 {q(w,.01)/1e3:5.0f} med {q(w,.5)/1e3:5.0f} p99 {q(w,.99)/1e3:5.0f} max {max(w)/1e3:5.0f} K armor {st.median([b or 0 for *_,b in v]):.0f} outcomes {dict(collections.Counter(k for _,k,_ in v))}")
