import sys, json, random
sys.path.insert(0, ".")
from w import *
codes = json.load(open("codes.json"))
N = int(sys.argv[1])
rep = {}
for wing, m in codes.items():
    ks = sorted(m); random.Random(1721).shuffle(ks)
    for c in ks[:N]:
        if c in rep: continue
        d = q('{ reportData { report(code: "%s") { startTime endTime zone { id } fights { id encounterID name difficulty kill startTime endTime gameZone { id } boundingBox { minX maxX minY maxY } enemyNPCs { gameID id instanceCount } } masterData { actors(type: "NPC") { id gameID name } } } } }' % c)
        rep[c] = d['reportData']['report']
json.dump(rep, open("reports.json", "w"))
print(len(rep), W.live, W.cached)
