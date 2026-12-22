"""references.py: the gathers of the five stored references before The Hoardmonger through the rule before this branch and this branch's, each with its own party's interrupts and stops
(those it cast in the run). Reach, own healing and damage are 26582959's (../i1903fi/reference.py), the only one with its healing cached, at the run's key level; healing 365k, its best 20 s."""
import collections, json, castlib as C, sys
from castlib import P
import reference as F          # ../i1903fi/reference.py
sys.path.insert(0, str(C.HERE.parent / "i1903eh" / "readers")); import ref_casts as RC
CD = {116705: 15, 6552: 15, 93985: 15, 106839: 15, 1766: 15, 57994: 12, 47528: 15, 183752: 15, 96231: 15, 2139: 24, 147362: 24, 187707: 15, 351338: 20, 19647: 24, 15487: 45, 78675: 60, 31935: 15}
AREA = {119381: (60, 3), 99: (30, 3), 5246: (90, 5), 192058: (60, 3), 46968: (40, 2), 179057: (45, 2), 8122: (45, 4), 207684: (90, 4)}; ONE = {115078: (45, 4), 5211: (60, 4), 107570: (30, 4), 408: (30, 4.6), 2094: (120, 5), 853: (45, 5), 221562: (45, 4), 22570: (30, 4)}
c = RC.mc.WclCache(RC.mc.runtime_root() / "cache" / "warcraftlogs"); LV = {p.stem: json.loads(p.read_text()) for p in RC.mc.MPLUS_STORE.glob("*/*.json")}
for sel in ("26582959", "27596246", "27681167", "27700909", "22980036"):
    r = RC.mc.resolve_ref(sel, c); act, _ = r.master(); own = r.owner(); rec = LV.get(sel, {}); lv = rec.get("level") or rec.get("mythic_level") or (rec.get("run") or {}).get("mythic_level") or 24
    kick = collections.Counter(); stop = collections.Counter()
    for e in r.events("Interrupts", "Friendlies", check=False):
        if e["type"] == "interrupt" and e.get("abilityGameID") in CD: kick[own.get(e["sourceID"], e["sourceID"]), e["abilityGameID"]] += 1
    for e in r.events("Casts", "Friendlies", check=False):
        if e["type"] == "cast" and e["abilityGameID"] in {**AREA, **ONE}: stop[e["sourceID"], e["abilityGameID"]] += 1
    life = {}
    for e in r.events("DamageDone", "Friendlies", check=False) or r.events("DamageTaken", "Enemies", check=False):
        g = act.get(e.get("targetID"), {}).get("gameID")
        if g in P.HP or g == 241812:
            k = (e["targetID"], e.get("targetInstance") or 0); t = r.fs(e["timestamp"]); a = life.get(k); life[k] = (a[0], t, g) if a else (t, t, g)
    boss = min([a[0] for a in life.values() if a[2] == 241812] or [1e9]); L = sorted(a for a in life.values() if a[2] != 241812 and a[0] < boss)
    G = []
    for a in L:                                             # a gather: creatures whose first hits follow within 15 s of the last one's while the fight goes on
        if G and a[0] <= max(x[0] for x in G[-1]) + 15 and a[0] <= max(x[1] for x in G[-1]): G[-1].append(a)
        else: G.append([a])
    C.setup(24, kicks=[(CD[s], 0, int(s == 57994)) for _, s in kick], stops=[(AREA[s][0], 0, AREA[s][1], 1, 1, 0) for _, s in stop if s in AREA] + [(ONE[s][0], 0, ONE[s][1], 0, 1, 0) for _, s in stop if s in ONE])
    k = 1.1 ** (lv - 24)
    print(f"{sel} +{lv}: interrupts of {len(kick)} members ({sum(kick.values())} landed), {len(stop)} stops; {len(G)} gathers before the boss at {boss:.0f} s")
    for i, g in enumerate(G):
        t0 = g[0][0]; before = [x for h in G[:i] for x in h if x[1] > t0 + 5]; n = sum(x[2] == C.TENDER for x in g + before); o = []
        if len(g) + len(before) < 5: continue
        tg = [(P.HP[x[2]], x[2], x[0] - t0) for x in g] + [(P.HP[x[2]] * max(.1, (x[1] - t0) / max(1, x[1] - x[0])), x[2], 0, 1) for x in before]
        for ver in ("new", "health", "cast"):
            R = P.project(ver, tg, F.bodies("new"), 12, F.D1 / k, F.RC.A, True, F.RC.GAIN, 1, 365e3 / k); o.append(f"{'before' if ver == 'new' else 'casts, health order' if ver == 'health' else 'this branch'} {R[0] and round(R[0])} s {'lives' if R[0] and R[1] is None else 'refused at %d s' % (R[1] or 0)}")
        print(f"   at {t0:4.0f} s {len(g):2d} creatures{f' and {len(before)} still fought' if before else ''}, {n} Tenders: " + "; ".join(o))
