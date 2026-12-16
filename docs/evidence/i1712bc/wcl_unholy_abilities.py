import importlib.util, importlib.machinery, sys, json
loader=importlib.machinery.SourceFileLoader('wclref','/home/accoleon/wowmidnight/tools/wcl-ref/wcl-ref')
spec=importlib.util.spec_from_loader('wclref',loader); m=importlib.util.module_from_spec(spec); loader.exec_module(m)
w=m.make_client(None,40,False,False)
q='{ reportData { report(code: "vNkXcCVTYx2p8BZD") { table(dataType: DamageDone, fightIDs: [1], sourceID: 12, viewBy: Ability) } } }'
t=m.report_of(w,q)['table']['data']
json.dump(t,open('/tmp/uh-ref-table.json','w'))
dur=t.get('totalTime',160200)/1000
for e in sorted(t['entries'],key=lambda e:-e['total']):
    print(f"{e['guid']:>8} {e['name'][:26]:26} {e['total']/160.2/1000:6.1f} k/s hits {e.get('hitCount',0):4} crit {e.get('critHitCount',0):4} uses {e.get('uses',0):3} per {e['total']/max(e.get('hitCount',1),1):8.0f} {e.get('type','')} {e.get('composition','')}")
print('total', sum(e['total'] for e in t['entries'])/160.2/1000, 'totalTime', t.get('totalTime'))
