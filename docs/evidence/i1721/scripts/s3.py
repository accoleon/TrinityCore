import sys, json, math
sys.path.insert(0, ".")
from w import *
segs = json.load(open("segs.json"))
ZI = {3316: None, 3317: (470.23, 0.12), 3318: (470.23, 0.12), 3319: (802.07, 0)}
res = []
for s in segs:
    if s['start'] != 'report-start' or not s['trash']: continue
    d = q('{ reportData { report(code: "%s") { events(startTime: 0, endTime: %d, includeResources: true, limit: 150, dataType: All) { data } } } }' % (s['code'], s['pull']))
    ev = [e for e in d['reportData']['report']['events']['data'] if e.get('x') is not None]
    first = ev[0]['timestamp'] if ev else None
    pts = [(round(e['timestamp']/1000,1), round(e['y']/100,1), round(-e['x']/100,1)) for e in ev[:200]]
    # earliest positions per source
    per = {}
    for e in ev:
        per.setdefault(e.get('sourceID'), (round(e['timestamp']/1000,1), round(e['y']/100,1), round(-e['x']/100,1)))
    res.append(dict(code=s['code'], wing=s['wing'], pull=round(s['pull']/1000,1), first_trash=round(s['first_trash']/1000,1), firstpos=sorted(per.values())[:8]))
for r in res:
    print(r['wing'], r['code'], 'pull', r['pull'], 'first trash', r['first_trash'], r['firstpos'])
json.dump(res, open("firstpos.json","w"))
print("live", W.live, "cached", W.cached)
