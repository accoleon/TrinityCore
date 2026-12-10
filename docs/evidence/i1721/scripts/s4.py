import sys, json, collections
sys.path.insert(0, ".")
from w import *
segs = json.load(open("segs.json")); rep = json.load(open("reports.json"))
out = {}
for s in segs:
    if s['start'] != 'report-start' or not s['trash'] or s['wing']==3316 and False: continue
    if s['pull'] - (s['first_trash'] or 0) > 400000: continue
    r = rep[s['code']]
    acts = {a['id']: (a['gameID'], a['name']) for a in r['masterData']['actors']}
    d = q('{ reportData { report(code: "%s") { events(startTime: 0, endTime: %d, hostilityType: Enemies, dataType: Deaths, includeResources: true, limit: 500) { data } } } }' % (s['code'], s['pull']))
    ev = d['reportData']['report']['events']['data']
    rows = []
    for e in ev:
        tid = e.get('targetID')
        g, n = acts.get(tid, (0, '?'))
        rows.append((round(e['timestamp']/1000), g, n, e.get('x') is not None and round(e['y']/100) , e.get('x') is not None and round(-e['x']/100)))
    out[s['code']] = dict(wing=s['wing'], pull=round(s['pull']/1000), deaths=rows)
    print(s['wing'], s['code'], 'pull', round(s['pull']/1000), len(rows), collections.Counter(n for _,_,n,_,_ in rows).most_common())
json.dump(out, open("deaths.json","w"))
print("live", W.live, "cached", W.cached)
