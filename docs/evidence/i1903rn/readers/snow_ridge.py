"""snow_ridge.py READERS PICKLEDIR KEY...: the snow field (first blow of pull 16 or 17 to the first of 25, 26 or 27) and the ridge (from there to the Sentinel of Winter's
first) of each key: seconds fighting, walking, waiting and recovering; seconds, party damage a second and wind seconds by the creatures alive; the seconds what the next
pull was refused for; every creature in the order it dies with its life; and how long the last one and the last two of each stretch of fight lived alone.
READERS: docs/evidence/i1903rg/readers; PICKLEDIR: one pickle per key of its mj.py."""
import sys, re, pickle, collections as C
sys.path.insert(0, sys.argv[1])
import mj, ref
W = {}
for l in open('/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide'):
    if m := re.match(r"route keystone/blood (\d+) spawn ([\d,]+)", l):
        for s in m[2].split(','): W[int(s)] = int(m[1])
ref.way = lambda *a: W
import keys
SENTINEL = 244100
for k in sys.argv[3:]:
    P = pickle.load(open(f"{sys.argv[2]}/{k}.pkl", "rb")); cl = keys.build(P)["cls"]
    sp, nm, first, last, kill, dmg = {}, {}, {}, {}, {}, C.Counter()
    for e in P["ev"]:
        d = e[4]
        if e[2] == "pull" and e[3] == "engaged": sp[d["guid"]] = d.get("spawn_id"); nm[d["guid"]] = d.get("name"); first.setdefault(d["guid"], e[0])
        if e[2] == "damage" and e[3] == "done" and d.get("target_entry"):
            g = d["target_guid"]; first.setdefault(g, e[0]); last[g] = e[0]; nm.setdefault(g, str(d["target_entry"])); dmg[int(e[0])] += d.get("amount") or 0
            if d["target_entry"] == SENTINEL: sp[g] = "S"
            if d.get("killed"): kill[g] = e[0]
    q = lambda *r: min((first[g] for g in first if W.get(sp.get(g)) in r), default=None)
    a, b = q(16, 17), q(25, 26, 27); c = min((first[g] for g in first if sp.get(g) == "S"), default=None)
    print(f"== {k}: snow field from {a and round(a)}, ridge from {b and round(b)}, Sentinel {c and round(c)}")
    end = {g: kill.get(g, last.get(g, first[g])) for g in first}
    rows = [(e[0], (e[4].get("why") or "") if e[4].get("result") in ("refused", "not_asked") else e[4].get("result")) for e in P["ev"] if e[2] == "pull" and e[3] == "leftover"]
    for name, x, y in (("snow field", a, b), ("ridge", b, c)):
        if x is None: continue
        y = y or len(cl); r = range(int(x), min(int(y), len(cl))); t = C.Counter(cl[i] for i in r)
        B = C.defaultdict(lambda: [0, 0]); hold = C.Counter()
        for i in r:
            n = sum(first[g] <= i <= end[g] for g in first if sp.get(g) != "S"); z = "0" if not n else "1-2" if n < 3 else "3-5" if n < 6 else "6-9" if n < 10 else "10+"
            B[z][0] += 1; B[z][1] += dmg[i]
            w = next((w for u, w in reversed(rows) if u <= i + 1), "")
            if n: hold[re.sub(r"^\d+:", "", (w or "").split(",")[-1])] += 1
        print(f"  {name} {len(r)} s: " + ", ".join(f"{u} {t[u]}" for u in ("fight", "walk", "wait", "recover")))
        print("    alive: " + " | ".join(f"{z} {B[z][0]} s at {B[z][1] / max(1, B[z][0]) / 1e6:.2f}M/s" for z in ("0", "1-2", "3-5", "6-9", "10+")))
        print("    with creatures alive the next pull stood at: " + ", ".join(f"{w or 'none'} {n}" for w, n in hold.most_common(9)))
        D = sorted((end[g], g) for g in first if x <= first[g] < y and end[g] - first[g] >= 3)
        print("    deaths: " + ", ".join(f"{nm[g]}{'' if W.get(sp.get(g)) else '*'} {W.get(sp.get(g), '')} {u:.0f} ({u - first[g]:.0f})" for u, g in D))
        one = sum(1 for i in r if sum(first[g] <= i <= end[g] for g in first if sp.get(g) != "S") == 1); print(f"    one creature alone {one} s")
