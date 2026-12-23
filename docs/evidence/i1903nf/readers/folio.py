"""folio.py DIR: raw hits (before versatility is taken out) of the Omnium Folio and Venomfang per player in the logs `wcl-ref events --json` wrote to DIR."""
import json, glob, sys, collections as C
for f in sorted(glob.glob(sys.argv[1] + '/folio-*.json')):
    k = json.load(open(f))["kills"][0]; print("==", k["report"], k["fight"], "dur", round(k["duration_s"]))
    o = C.defaultdict(C.Counter)
    for e in k["events"]:
        if "amount" in e: o[e["ability"], e["source"]][e.get("unmitigatedAmount", e["amount"])] += 1
    for x, c in sorted(o.items()):
        n = sum(c.values())
        if n > 20: print("  ", x[0], x[1], n, "min", min(c), c.most_common(5))
