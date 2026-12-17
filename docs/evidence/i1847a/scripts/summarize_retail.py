import json, sys, collections, statistics as st
d = json.load(open(sys.argv[1]))
win = [(158, 162.5, "pre"), (162.5, 168.5, "submerge"), (168.5, 190, "emergence")]
for f in d:
    print(f"== {f['code']}#{f['fight']} size {f['size']} kill {f['kill']}")
    for lo, hi, lab in win:
        agg = collections.defaultdict(lambda: [0, 0, set(), 0])
        for e in f["damage"]:
            if lo <= e["t"] < hi:
                a = agg[(e["ability"], e["name"])]
                a[0] += e["amount"] + e["absorbed"]; a[1] += 1; a[2].add(e["target"]); a[3] = max(a[3], e["amount"] + e["absorbed"])
        print(f"  [{lab} {lo}-{hi}] " + "; ".join(f"{n} {i} total {v[0]} hits {v[1]} victims {len(v[2])} max {v[3]}" for (i, n), v in sorted(agg.items(), key=lambda kv: -kv[1][0])[:8]))
    for x in f["deaths"]:
        print(f"  death {x['t']} {x['spec']} by {x['killer']} {x['name']}")
