"""lib.py: gathers ("stands") of one Feral or Outlaw in one shape, from Warcraft Logs fights (fetch.py) and from our archives (../i1903eu/pack_lib.py).

A creature is alive between the player's own first and last hit on it (both sides alike: no other member's hits are read). A stand starts at the first
second in which the player hits 3 creatures while 5 or more get their first hit within 5 s before or after, at least 20 s after the last start. It ends when fewer than 3
are alive, at the next start or after 40 s. Stands in which a boss is hit are left out. Damage is scaled to our attack power (AP), with the ratio printed by refs()."""
import json, os, pickle, sys
from collections import defaultdict
from pathlib import Path
HERE = Path(__file__).resolve().parent; sys.path[:0] = [str(HERE.parent / "i1903eu")]
FULL = {"Feral": "Druid-Feral", "Outlaw": "Rogue-Outlaw"}
BINS = ((5, 7), (8, 12), (13, 99))
BOSS = set()


class Run: pass
class Stand: pass


def med(v, q=.5):
    v = sorted(v)
    if not v: return float("nan")
    x = q * (len(v) - 1); i = int(x); return v[i] + (v[min(i + 1, len(v) - 1)] - v[i]) * (x - i)


def ref_runs(spec):
    p = Path(f"/tmp/fy/runs-{spec}.pkl")
    if p.exists(): return pickle.loads(p.read_bytes())
    argv, sys.argv = sys.argv, ["x", "--offline"]; import fetch; sys.argv = argv
    out = []
    for k in fetch.picks():
        if k["spec"] != spec: continue
        try: r = fetch.load(k)
        except (SystemExit, fetch.wcl.WclError): continue
        q = Run(); q.label = f"{fetch.E[k['enc']]} +{k['key']}"; q.enc, q.key, q.dps = k["enc"], k["key"], k["dps"]; a = r["fight_rec"]["startTime"]; f = lambda e: (e["timestamp"] - a) / 1000
        ac = r["actors"]; ok = lambda i: i in ac and ac[i]["type"] == "NPC"
        q.boss = {i for i, x in ac.items() if x["subType"] == "Boss"}
        q.dmg = [(f(e), 0 if e["abilityGameID"] == 1 else e["abilityGameID"], e.get("amount", 0) + e.get("absorbed", 0), f'{e["targetID"]}.{e.get("targetInstance", 0)}', e.get("hitType") == 2, bool(e.get("tick")), e.get("buffs", ""), e["targetID"] in q.boss) for e in r["dmg"] if e["type"] == "damage" and ok(e.get("targetID"))]
        q.casts = [(f(e), e["abilityGameID"], {c["type"]: (c["amount"], c["max"], c.get("cost", 0)) for c in e.get("classResources") or []}, e.get("attackPower", 0)) for e in r["casts"] if e["type"] == "cast"]
        q.buffs = [(f(e), e["type"], e["abilityGameID"], e.get("stack", 0)) for e in r["buffs"]]
        il = [e["itemLevel"] for e in r["casts"] if e.get("itemLevel", 0) > 100]; q.ilvl = med(il)
        q.ap = med([c[3] for c in q.casts if c[3]]); q.info = r["info"][0] if r["info"] else {}; q.ref = True; out.append(q)
    p.write_bytes(pickle.dumps(out)); return out


def our_runs(spec):
    import pack_lib as L; L.ARCH["dn"] = "i1903dn/bots-events-final.sqlite.zst:3"; out = []
    for k in L.ARCH:
        for s in L.ours(k):
            if FULL[spec] not in s.dmg: continue
            q = Run(); q.label = s.label; q.ref = False; q.key = 24; q.enc = 12825
            q.dmg = [(x[0], x[1], x[2], x[3], x[4], None, "", False) for x in s.dmg[FULL[spec]]]; q.casts = [(t, a, {}, 0) for t, a in s.casts.get(FULL[spec], ())]; q.buffs = []; q.arch = k; out.append(q)
    return out


def stands(q):
    d = sorted(q.dmg); life = {}
    for x in d:
        a = life.get(x[3]); life[x[3]] = (a[0], x[0]) if a else (x[0], x[0])
    life = {k: v for k, v in life.items() if v[1] - v[0] >= 1}; bt = {x[3] for x in d if x[7]}
    first = sorted(v[0] for v in life.values()); sec = defaultdict(set)
    for x in d:
        if x[3] in life: sec[int(x[0])].add(x[3])
    alive = lambda t: sum(a <= t <= b for a, b in life.values())
    out, last, end = [], -99, 0
    ks = sorted(sec)
    for k in ks:
        if k - last < 20 or len(sec[k]) < 3 or sum(k - 5 <= t < k + 5 for t in first) < 5: continue
        out.append(k); last = k
    R = []
    for i, k in enumerate(out):
        s = Stand(); s.q, s.S = q, k; lim = min([k + 40] + out[i + 1:i + 2]); e = k
        while e < lim and alive(e + .5) >= 3: e += 1
        s.len = e - k; s.n = {j: alive(k + j + .5) for j in range(s.len)}; s.peak = max([s.n[j] for j in range(min(10, s.len))] or [0])
        if s.len < 5 or s.peak < 5: continue
        s.dmg = [(x[0] - k, *x[1:]) for x in d if k <= x[0] < e]; s.casts = [(c[0] - k, *c[1:]) for c in q.casts if k <= c[0] < e]
        s.boss = any(x[7] for x in s.dmg); s.life = {t: (a - k, b - k) for t, (a, b) in life.items() if b >= k and a < e}
        if not s.boss: R.append(s)
    return R


def windows(ss, lo, hi):
    """[(mean alive, damage a second, stand, seconds)] of the part of each stand in [lo, hi), 5 s and more"""
    out = []
    for s in ss:
        b = min(hi, s.len)
        if b - lo < 5: continue
        out.append((sum(s.n[j] for j in range(lo, b)) / (b - lo), sum(x[2] for x in s.dmg if lo <= x[0] < b) / (b - lo), s, b - lo))
    return out


def bin_of(n): return next((b for b in BINS if b[0] - .5 <= n < b[1] + .5), None)
