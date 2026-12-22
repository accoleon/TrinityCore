"""late_bellows.py DB RUNS [FIRST]: for each member at each bellow from number FIRST (default 5) on: the own defensives' auras standing at the hit, the seconds since each of its
defensives was last pressed (ready = longer ago than its cooldown), its health before and after, death within 8 s. Cooldowns are the shortest gap seen between two presses."""
import collections, json, sys
from dps_compare import *
c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")]); first = int(sys.argv[3]) if len(sys.argv) > 3 else 5; sp = mpc.Spells()
DEF = {"Brewmaster": ["Fortifying Brew", "Celestial Infusion", "Expel Harm"], "Restoration": ["Astral Shift", "Stone Bulwark Totem", "Earth Elemental"], "Arms": ["Die by the Sword", "Defensive Stance", "Impending Victory", "Spell Reflection"], "Outlaw": ["Feint", "Cloak of Shadows", "Evasion", "Crimson Vial"], "Feral": ["Barkskin", "Survival Instincts", "Bear Form", "Frenzied Regeneration"]}
U = {s: collections.defaultdict(list) for s in DEF}; gap = {}; rows = []
for k, t, m, o, run in pulls:
    for g, s in m.items():
        P = collections.defaultdict(list)
        for x, p in c.execute("select t,payload from event where run_id=? and guid=? and t between ? and ? and (type in('cast_verified','cast_unverified') or (type='aura' and payload like '%\"what\":\"apply\"%'))", (run, g, o - 30000, o + t * 1000 + 45000)):
            n = sp.name(json.loads(p)["spell"])
            if n in DEF[s] and (not P[n] or (x - o) / 1e3 - P[n][-1] > 3): P[n].append((x - o) / 1e3)
        for n, v in P.items():
            for a, b in zip(v, v[1:]): gap[s, n] = min(gap.get((s, n), 999), b - a)
        U[s][run, k] = P
for k, t, m, o, run in pulls:
    q = ",".join(map(str, m)); H = collections.OrderedDict()
    for x, g, p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and t between ? and ? and type='taken' and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1234681,%') and payload like '%\"kind\":\"spell\"%' order by t", (run, o, o + t * 1000 + 6000)):
        x = (x - o) / 1e3; b = next((b for b in H if abs(b - x) < 6), None)
        if b is None: H[b := x] = {}
        H[b].setdefault(g, json.loads(p))
    for b, hit in H.items():
        n = round((b - 8) / 40.1) + 1
        if n < first: continue
        for g, s in m.items():
            if g not in hit: continue
            P = U[s][run, k]; d = hit[g]; dead = c.execute("select min(t) from event where run_id=? and guid=? and type='died' and t between ? and ?", (run, g, o + b * 1e3 - 200, o + b * 1e3 + 8000)).fetchone()[0]
            st = []
            for z in DEF[s]:
                last = max((x for x in P[z] if x <= b + .1), default=None); st.append(f"{z.split()[0][:9]} " + ("never" if last is None else f"{b - last:.0f}s") + (" READY" if last is None or b - last > gap.get((s, z), 999) - .5 else ""))
            rows.append((s, n, k, f"{d['original'] / 1e3:.0f} raw {d['damage'] / 1e3:.0f} taken of {d['max_hp'] / 1e3:.0f}, left {d['hp'] / 1e3 :.0f}{' DIED' if dead else ''} | " + ", ".join(st)))
print("shortest gaps", {f"{a[1]}": round(v) for a, v in gap.items()})
for r in sorted(rows, key=lambda r: (list(DEF).index(r[0]), r[1])): print(r[0][:5], r[1], r[2], r[3])
