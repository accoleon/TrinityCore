import json, sys, collections
for f in sys.argv[1:]:
    d = json.load(open(f))
    k = d["kills"][0]
    per = collections.defaultdict(lambda: collections.defaultdict(list))
    for e in k["events"]:
        per[e["source"]][e["ability_name"]].append(round(e["t_s"], 1))
    print(f"== {k['report']}#{k['fight']} {k['duration_s']:.1f} s")
    for src in sorted(per, key=lambda s: s.split('#')[0]):
        print(f"  {src:28} " + "; ".join(f"{a} {', '.join(map(str, ts))}" for a, ts in sorted(per[src].items(), key=lambda x: x[1][0])))
