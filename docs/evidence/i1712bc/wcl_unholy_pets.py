import importlib.util, importlib.machinery, sys, json, collections
loader=importlib.machinery.SourceFileLoader('wclref','/home/accoleon/wowmidnight/tools/wcl-ref/wcl-ref')
spec=importlib.util.spec_from_loader('wclref',loader); m=importlib.util.module_from_spec(spec); loader.exec_module(m)
w=m.make_client(None,40,False,False)
r=m.report_of(w,'{ reportData { report(code: "vNkXcCVTYx2p8BZD") { masterData { actors(type: "Pet") { id name gameID petOwner } } } } }')
pets=[a for a in r['masterData']['actors'] if a['petOwner']==12]
print(pets)
for p in pets:
    t=m.report_of(w,'{ reportData { report(code: "vNkXcCVTYx2p8BZD") { table(dataType: DamageDone, fightIDs: [1], sourceID: %d, viewBy: Ability) } } }'%p['id'])['table']['data']
    print('==',p['name'],p['gameID'])
    for e in sorted(t['entries'],key=lambda e:-e['total']):
        print(f"   {e['guid']:>8} {e['name'][:26]:26} {e['total']/160.2/1000:6.2f} k/s hits {e.get('hitCount',0):4} per {e['total']/max(e.get('hitCount',1),1):8.0f}")
