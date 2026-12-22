"""press_times.py: when a personal defensive or raid cooldown is pressed against the bellow it serves (s from the hit; -10 to +10), references against ours +24."""
import json, collections, sqlite3, sys
S = "/home/accoleon/wowmidnight-runtime/scratch/i1903gh/"
def show(title, rows):
    print(title); g = collections.defaultdict(list)
    for spec, name, t in rows: g[spec, name].append(t)
    for k, v in sorted(g.items()): v.sort(); b = sum(-10 <= x <= -.05 for x in v); print(f"  {k[0]:20} {k[1]:24} n {len(v):3}  before the hit {b:3}  after {len(v) - b:3}  median {v[len(v) // 2]:+.1f}")
D = {"Barkskin", "Survival Instincts", "Die by the Sword", "Spell Reflection", "Feint", "Astral Shift", "Rallying Cry", "Spirit Link Totem", "Healing Tide Totem", "Fortifying Brew", "Divine Protection", "Aura Mastery", "Frenzied Regeneration", "Bear Form", "Crimson Vial", "Cloak of Shadows", "Evasion", "Defensive Stance", "Impending Victory", "Stoneform", "Ironbark", "Avenging Wrath", "Ascendance", "Stoneclaw Totem", "Nature's Swiftness", "Celestial Infusion"}
K = json.load(open(S + "kills.json")); rows = []
for k in K:
    if k["level"] < 20: continue
    hits = []
    for e in k["taken"]:
        if e["abilityGameID"] in (1234681, 1235125) and not e.get("tick") and (not hits or e["t"] - hits[-1] > 15): hits.append(e["t"])
    for e in k["pcasts"]:
        n = k["abilities"].get(str(e["abilityGameID"]))
        if e["type"] == "cast" and n in D:
            h = min(hits, key=lambda h: abs(e["t"] - h))
            if abs(e["t"] - h) <= 10: rows.append((k["players"].get(str(e["sourceID"]), "?"), n, e["t"] - h))
show("references +21 to +25", rows)
ID = {22812: "Barkskin", 61336: "Survival Instincts", 118038: "Die by the Sword", 23920: "Spell Reflection", 1966: "Feint", 108271: "Astral Shift", 97462: "Rallying Cry", 98008: "Spirit Link Totem", 108280: "Healing Tide Totem", 115203: "Fortifying Brew", 22842: "Frenzied Regeneration", 5487: "Bear Form", 185311: "Crimson Vial", 31224: "Cloak of Shadows", 5277: "Evasion", 386208: "Defensive Stance", 202168: "Impending Victory", 378081: "Nature's Swiftness", 322507: "Celestial Infusion", 20594: "Stoneform"}
db, run, lv = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]); c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); nm = dict(c.execute("select guid,name from bot")); SP = {"Viad": "Brewmaster", "Kuko": "Restoration", "Tufl": "Feral", "Tret": "Arms", "Saed": "Outlaw"}
O = json.load(open(sys.argv[4])); H = collections.defaultdict(set); rows = []; use = collections.Counter()
for r in O:
    if r["level"] == lv: H[r["pull"]].add(r["t"])
for e, o, z in c.execute("select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207", (run,)).fetchall():
    if e not in H: continue
    for g, in c.execute("select guid from encounter_player where encounter=?", (e,)).fetchall():
        for t, p in c.execute("select t,payload from event where guid=? and t between ? and ? and ((feature='cooldown' and type='cast') or (feature='rotation' and type='cast_verified'))", (g, o - 5000, z)):
            s = json.loads(p).get("spell") or json.loads(p).get("spell_id")
            if s in ID:
                x = (t - o) / 1000; h = min(H[e], key=lambda h: abs(x - h))
                if abs(x - h) <= 10: rows.append((SP.get(nm[g][:4], "?"), ID[s], x - h))
show(f"ours +{lv}, {len(H)} pulls", rows)
