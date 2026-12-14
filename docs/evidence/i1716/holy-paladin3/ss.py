import json, pathlib, sys
root = pathlib.Path('/home/accoleon/wowmidnight')
sys.path.insert(0, str(root / 'tools' / 'lib'))
import wcl as wcllib
c = wcllib.Wcl(pathlib.Path.home() / 'wowmidnight-runtime/cache/warcraftlogs')
for ab in (85222, 25914):
    r=c.query('{ reportData { report(code: "Qd8PDF6ZC7MtLWXG") { events(fightIDs: [22], sourceID: 324, dataType: Healing, abilityID: %d, limit: 400) { data } } } }' % ab)
    ev=(r.get('data') or r)['reportData']['report']['events']['data']
    ts=sorted(set(e['timestamp'] for e in ev))
    groups=[]; 
    for t in ts:
        if groups and t-groups[-1][-1]<=600: groups[-1].append(t)
        else: groups.append([t])
    first=second=0; nf=ns=0
    for g in groups:
        if len(g)>=2:
            a=[e for e in ev if e['timestamp']==g[0]]; b=[e for e in ev if e['timestamp'] in g[1:]]
            first+=sum(e['amount']+e.get('overheal',0)+e.get('absorbed',0) for e in a)/len(a); nf+=1
            second+=sum(e['amount']+e.get('overheal',0)+e.get('absorbed',0) for e in b)/len(b); ns+=1
    print(ab, 'events', len(ev), 'groups', len(groups), 'paired', nf, 'second/first raw per hit %.2f' % (second/first if first else 0))
