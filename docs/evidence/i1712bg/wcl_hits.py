import importlib.util, importlib.machinery, sys, json, collections, statistics
loader=importlib.machinery.SourceFileLoader('wclref','/home/accoleon/wowmidnight/tools/wcl-ref/wcl-ref')
spec=importlib.util.spec_from_loader('wclref',loader); m=importlib.util.module_from_spec(spec); loader.exec_module(m)
w=m.make_client(None,40,False,False)
code="vNkXcCVTYx2p8BZD"
for sid,name in [(55,'Magus'),(61,'Lord'),(62,'Abom'),(65,'BloodBeast'),(59,'LesserGhoul'),(29,'RisenGhoul')]:
    evs=[];start=0
    while start is not None:
        r=m.report_of(w,'{ reportData { report(code: "%s") { fights(fightIDs:[1]){startTime endTime} events(fightIDs:[1], dataType: DamageDone, sourceID: %d, startTime: %s, endTime: 99999999999, limit: 10000) { data nextPageTimestamp } } } }'%(code,sid,start or 0))
        e=r['events']; evs+=e['data']; start=e.get('nextPageTimestamp')
    g=collections.defaultdict(lambda: collections.defaultdict(list))
    for e in evs:
        if e.get('type')!='damage': continue
        amt=e.get('amount',0)+e.get('absorbed',0)+e.get('overkill',0)
        g[e.get('abilityGameID')][e.get('hitType')].append((amt,e.get('tick',False)))
    for ab,ht in g.items():
        s=' '.join(f"hit{h}:n={len(v)} med={statistics.median([a for a,_ in v]):.0f}" for h,v in sorted(ht.items()))
        print(name,ab,s)
