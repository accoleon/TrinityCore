import sys, json, collections
sys.path.insert(0, ".")
from w import *
rep = json.load(open("reports.json"))
picks = {3316: "XgR16wYJtPfF8Bn9", 3317: "Tjm8zxDkN1WFGpCh", 3318: "xGaMWwR34AVKgHhz", 3319: "nfJa4bWtY6L18NzG"}
pulls = {s['code']: s['pull'] for s in json.load(open("segs.json")) if s['start']=='report-start'}
res = {}
for w, code in picks.items():
    acts = {a['id']: (a['gameID'], a['name']) for a in rep[code]['masterData']['actors']}
    first = {}
    t = 0
    for page in range(6):
        d = q('{ reportData { report(code: "%s") { events(startTime: %d, endTime: %d, hostilityType: Enemies, dataType: DamageTaken, includeResources: true, limit: 2000) { data nextPageTimestamp } } } }' % (code, t, pulls[code]))
        e = d['reportData']['report']['events']
        for ev in e['data']:
            k = (ev.get('targetID'), ev.get('targetInstance', 0))
            if k not in first and ev.get('x') is not None and ev.get('hitPoints') is not None:
                first[k] = (round(ev['timestamp']/1000,1), acts.get(k[0], (0,'?')), round(ev['y']/100,1), round(-ev['x']/100,1))
        if not e['nextPageTimestamp']: break
        t = e['nextPageTimestamp']
    res[w] = sorted(first.values())
    print("== wing", w, code, "pull", round(pulls[code]/1000))
    for r in res[w]: print("  ", r)
json.dump({str(k): v for k, v in res.items()}, open("trashpos.json", "w"))
print("live", W.live, "cached", W.cached)
