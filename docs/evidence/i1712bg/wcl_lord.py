import importlib.util, importlib.machinery, collections, statistics
loader=importlib.machinery.SourceFileLoader('wclref','/home/accoleon/wowmidnight/tools/wcl-ref/wcl-ref')
spec=importlib.util.spec_from_loader('wclref',loader); m=importlib.util.module_from_spec(spec); loader.exec_module(m)
w=m.make_client(None,40,False,False)
def evs(sid):
    r=m.report_of(w,'{ reportData { report(code: "vNkXcCVTYx2p8BZD") { fights(fightIDs:[1]){startTime} events(fightIDs:[1], dataType: DamageDone, sourceID: %d, startTime:0, endTime: 99999999999, limit: 10000) { data } } } }'%sid)
    st=r['fights'][0]['startTime']
    return [(round((e['timestamp']-st)/1000,1),e.get('sourceInstance'),e['abilityGameID'],e.get('hitType'),e.get('amount',0)+e.get('absorbed',0)+e.get('overkill',0),e.get('targetID')) for e in r['events']['data'] if e['type']=='damage']
lord=evs(61); mag=evs(55)
by=collections.defaultdict(list)
for t,i,a,h,amt,tg in lord:
    if h==1: by[i].append((t,amt))
for i,v in sorted(by.items(), key=lambda kv: kv[1][0][0]):
    t0,t1=v[0][0],v[-1][0]
    mb=[amt for t,ii,a,h,amt,tg in mag if a==1297055 and h==1 and t0-10<=t<=t1+10]
    print(f"lord inst {i} t {t0:6.1f}-{t1:6.1f} noncrit n={len(v)} med={statistics.median(a for _,a in v):.0f} min={min(a for _,a in v)} max={max(a for _,a in v)}  magusNB noncrit med={statistics.median(mb) if mb else 0:.0f} n={len(mb)}")
