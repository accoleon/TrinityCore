import sys, json
sys.path.insert(0, ".")
from w import *
FIRST = {3316: 3470, 3317: 3445, 3318: 3497, 3319: 3429}
out = {}
for wing, enc in FIRST.items():
    d = q('{ worldData { encounter(id: %d) { characterRankings(difficulty: 1, metric: dps, page: 1) } } }' % enc)
    seen = {}
    for r in d['worldData']['encounter']['characterRankings']['rankings']:
        seen.setdefault(r['report']['code'], r['report']['fightID'])
    out[wing] = seen
    print(wing, len(seen))
json.dump(out, open("codes.json", "w"), indent=1)
print("live", W.live, "cached", W.cached)
