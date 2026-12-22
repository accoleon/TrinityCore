"""Client data of the abilities in a lastticks.py table: who casts it, duration, period, aura type and the attributes that
bear on periodic effects. Usage: dbinfo.py TABLE.txt EV.pickle"""
import collections, gzip, json, pickle, re, sys
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2")
import wowdb2
R = "/home/accoleon/wowmidnight-runtime/cache/"
ev = pickle.load(open(sys.argv[2], "rb")); rows = [l.split(None, 3) for l in open(sys.argv[1])][1:]
act = {}
for n, q in json.load(open(R + "mplus-compare/wcl-index.json"))["files"].items():
    m = re.search(r'code: "(\w+)"', q)
    if m and m[1] in ev and "masterData" in q:
        md = json.load(gzip.open(R + "warcraftlogs/" + n, "rt"))["data"]["reportData"]["report"].get("masterData") or {}
        for a in md.get("actors") or []: act[(m[1], a["id"])] = a.get("type")
who = collections.defaultdict(collections.Counter)
for c, l in ev.items():
    for e in l:
        if e.get("tick"): who[e["abilityGameID"]][act.get((c, e.get("sourceID")), "?")] += 1
T = lambda t: wowdb2.open_table(t)
ids = {int(r[1]) for r in rows}
name = T("SpellName"); misc = {r.get("SpellID"): r for r in T("SpellMisc").records if r.get("SpellID") in ids}
dur = T("SpellDuration"); eff = collections.defaultdict(list)
for r in T("SpellEffect").records:
    if r.get("SpellID") in ids and r.get("EffectAuraPeriod"): eff[r.get("SpellID")].append((r.get("EffectAura"), r.get("EffectAuraPeriod")))
FL = {(5, 0x200): "INITIAL", (5, 0x2000): "SPELLHASTE", (8, 0x400000): "MELEEHASTE", (8, 0x20000): "HASTEDUR", (10, 0x4000): "ROLLING",
      (13, 0x100000): "PANDEMIC", (1, 4): "CHANNEL", (1, 0x40): "CHANNEL"}
print("type ability name | caster | duration period(aura type) duration%period | attributes | runs short share fit")
for r in rows:
    i = int(r[1]); m = misc.get(i); A = [(m.get(f"Attributes{k+1}") or 0) & 0xffffffff for k in range(17)] if m else [0] * 17
    d = dur.id(m.get("DurationIndex")) if m and m.get("DurationIndex") else None
    ms = next((d.get(f) for f in d.db2.field_names if f != "ID" and d.get(f)), 0) if d else 0
    fl = [v for (k, b), v in FL.items() if A[k] & b]
    p = sorted(set(eff[i])); nm = name.id(i)
    print(r[0], i, nm.get("Name") if nm else "?", "|", who[i].most_common(1)[0][0], "|", ms, " ".join(f"{b}({a})" for a, b in p), [ms % b for a, b in p], "|", ",".join(fl), "|", " ".join(r[3].split()))
