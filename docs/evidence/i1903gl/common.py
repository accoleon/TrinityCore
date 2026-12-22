"""common.py: one shape for the stored runs (/tmp/gl/ref-*.pkl) and the parties of the wave (/tmp/gk/*.pkl).
hits (t, victim, spell, creature, entry, raw, health lost, absorbed, hp after, max hp, x, y); mobs {creature: [first, last, entry]}; feet {member: [(t, x, y)]} (yards)."""
import pickle, collections, bisect, statistics as st
from pathlib import Path
REFS = ["26135323", "24884139", "22537757", "22980036", "27700909", "27681167", "26582959", "27596246"]
P20, P24 = ["ta", "tb", "tc", "td", "te", "tf"], ["ua", "ub", "uc", "ud", "ue", "uf"]
RS, DIVE, BLEED, BOLT, FEAST, GROUND = 1297699, 1238440, 1238439, 1241214, 1238725, 1297701
NAME = {RS: "Rotten Supplies", BLEED: "Razor Dive", BOLT: "Earth Bolt", FEAST: "Feast of Misery", GROUND: "Rotten Ground"}
CASTER = {RS: 241813, BLEED: 241816, BOLT: 241814, FEAST: 245855, GROUND: 241813}
ENT = {241808: "Matriarch", 241809: "Yearling", 241813: "Gatherer", 241814: "Tender", 241816: "Striker", 245752: "Striker", 245855: "Hunger"}
class Run: pass
def ref(sel):
    d = pickle.load(open(f"/tmp/gl/ref-{sel}.pkl", "rb")); r = Run(); r.n = f"r{d['key']}"; r.key = d["key"]; r.kind = "ref"; r.hoard = d["hoard"]; r.d = d
    r.role = d["players"]; r.tank = [i for i, s in r.role.items() if s.split("-")[1] in ("Brewmaster", "Guardian", "Blood", "Protection")][0]
    r.hits = [(h[0], h[1], h[2], h[3], 241816 if h[4] == 245752 else h[4], h[5], h[6], h[7], h[8], h[9], (h[10] or 0) / 100, (h[11] or 0) / 100) for h in d["hits"]]
    r.mobs = {m: [a, b, 241816 if e == 245752 else e] for m, (a, b, e) in d["mobs"].items() if e in ENT}
    r.feet = collections.defaultdict(list)
    for h in r.hits:
        if h[10]: r.feet[h[1]].append((h[0], h[10], h[11]))
    for t, g, sp, nm, x, y, tg in d["pcasts"]:
        if x is not None: r.feet[g].append((t, x / 100, y / 100) if abs(x) > 20000 else (t, x, y))
    for v in r.feet.values(): v.sort()
    return r
def ours(n):
    d = pickle.load(open(f"/tmp/gk/{n}.pkl", "rb")); r = Run(); r.n = n; r.key = 20 if n[0] == "t" else 24; r.kind = "ours"; r.hoard = d["hoard"]; r.d = d
    R = {"Viad": "Tank", "Kuko": "Resto", "Tufl": "Feral", "Tret": "Arms", "Saed": "Outlaw"}; r.role = {g: R[x] for g, x in d["names"].items()}; r.tank = [g for g, x in r.role.items() if x == "Tank"][0]
    r.hits, r.mobs, r.feet = [], {}, collections.defaultdict(list)
    for t, g, k, x, y, p in d["ev"]:
        if g and x: r.feet[g].append((t, x, y))
        if t < 0 or t > r.hoard: continue
        if k == "damage/taken" and g in r.role:
            e = 241816 if p["source_entry"] == 245752 else p["source_entry"]
            r.hits.append((t, g, p["spell"], p["source_guid"], e, p["original"], p["health_removed"], p["absorbed"], p["hp"], p["max_hp"], x, y))
        if k in ("damage/taken", "damage/done"):
            m, e = (p["source_guid"], p["source_entry"]) if k == "damage/taken" else (p["target_guid"], p["target_entry"])
            if e in ENT: q = r.mobs.setdefault(m, [t, t, 241816 if e == 245752 else e]); q[1] = t
    return r
def q(v, k=(.1, .5, .9)):
    v = sorted(v); return "/".join(f"{v[min(len(v) - 1, int(len(v) * x))]:.2f}".rstrip("0").rstrip(".") for x in k) if v else "-"
def alive(r, t, e=None, slack=2): return [m for m, (a, b, en) in r.mobs.items() if a <= t and b >= t - slack and (e is None or en == e)]
