import gzip, json, sys, statistics as st
d = json.load(gzip.open(sys.argv[1]))
ev = None
def find(o):
    global ev
    if isinstance(o, dict):
        if 'data' in o and isinstance(o['data'], list) and o['data'] and 'timestamp' in o['data'][0]:
            ev = o['data']; return
        for v in o.values(): find(v)
find(d)
by = {}
for e in ev:
    if e['type'] != 'heal' or e.get('sourceID') not in (10,) and e['abilityGameID'] != 52042 and e['abilityGameID'] != 1267745: continue
    raw = e.get('amount',0) + e.get('overheal',0) + e.get('absorbed',0)
    k = (e['abilityGameID'], 'tick' if e.get('tick') else 'direct', 'crit' if e.get('hitType')==2 else 'hit')
    by.setdefault(k, []).append((raw, e.get('amount',0)))
for k in sorted(by):
    v = by[k]; raws = [r for r,_ in v]; eff = sum(a for _,a in v)
    print(k, 'n=%d raw_median=%d raw_max=%d raw_sum=%d eff_sum=%d overheal%%=%.0f' % (len(v), st.median(raws), max(raws), sum(raws), eff, 100*(1-eff/max(1,sum(raws)))))
