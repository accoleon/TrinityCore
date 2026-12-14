import json, subprocess, sys
W = "/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2"
def q(*a):
    r = subprocess.run([W, "--json", *a], capture_output=True, text=True)
    try: return json.loads(r.stdout)
    except Exception: return []
ids = {}
for f in sys.argv[1:]:
    d = json.load(open(f))
    for p in d["players"]:
        for sid, c in p.get("cast_counts", {}).items():
            ids.setdefault(sid, (c["name"], set()))[1].add(p["spec"])
res = {}
for sid, (nm, specs) in ids.items():
    cd = q("find", "SpellCooldowns", "--where", f"SpellID={sid}")
    best = max([max(c.get("RecoveryTime", 0), c.get("CategoryRecoveryTime", 0)) for c in cd] + [0])
    ch = 0
    for c in q("find", "SpellCategories", "--where", f"SpellID={sid}"):
        if c.get("ChargeCategory"):
            g = q("get", "SpellCategory", "--id", str(c["ChargeCategory"]))
            g = g[0] if isinstance(g, list) and g else g
            if isinstance(g, dict) and g.get("MaxCharges"): ch = g["ChargeRecoveryTime"]
    eff = max(best, ch)
    if eff >= 45000:
        res[sid] = {"name": nm, "cd_s": best // 1000, "charge_s": ch // 1000, "specs": sorted(specs)}
        print(sid, nm, best // 1000, ch // 1000, sorted(specs), flush=True)
json.dump(res, open("/tmp/i1716cd2/refcds.json", "w"), indent=1)
