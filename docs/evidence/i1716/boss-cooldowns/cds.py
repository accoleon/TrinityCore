import json, re, subprocess, sys, glob, os
W = "/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2"
def q(*a):
    r = subprocess.run([W, "--json", *a], capture_output=True, text=True)
    try: return json.loads(r.stdout)
    except Exception: return []
def name(sid):
    r = subprocess.run([W, "spell", str(sid)], capture_output=True, text=True)
    m = re.match(r"== \d+ (.*)", r.stdout)
    return m.group(1) if m else "?"
D = sys.argv[1]
for f in sys.argv[2:]:
    txt = open(os.path.join(D, f)).read()
    ids = []
    for line in txt.splitlines():
        if line.startswith("#"): continue
        for m in re.finditer(r"->\s*cast\s+(\d+)", line):
            if m.group(1) not in ids: ids.append(m.group(1))
    out = []
    for sid in ids:
        cd = q("find", "SpellCooldowns", "--where", f"SpellID={sid}")
        rec = max([c.get("RecoveryTime", 0) for c in cd] + [0])
        cat = max([c.get("CategoryRecoveryTime", 0) for c in cd] + [0])
        ch = ""
        for c in q("find", "SpellCategories", "--where", f"SpellID={sid}"):
            cc = c.get("ChargeCategory", 0)
            if cc:
                g = q("get", "SpellCategory", "--id", str(cc))
                g = g[0] if isinstance(g, list) and g else g
                if isinstance(g, dict) and g.get("MaxCharges"):
                    ch = f"{g['MaxCharges']}x{g['ChargeRecoveryTime']//1000}s"
        best = max(rec, cat)
        if best >= 45000 or (ch and int(ch.split('x')[1][:-1]) >= 45):
            out.append(f"  {sid:>8} {name(sid):32} cd={rec//1000}s cat={cat//1000}s charges={ch}")
    print(f)
    print("\n".join(out))
