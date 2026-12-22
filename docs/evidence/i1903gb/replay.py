#!/usr/bin/env python3
"""Nalorakk 246404 as five health bars from the pull to 223 s, our script's schedule, our party: ../i1903fh/replay.py corrected. replay.py [DRAWS]
Corrected here (README.md, section 1): the tank is our own Brewmaster (tank.py: Stagger, brews, Fortifying Brew as ../i1903fr made it) instead of the reference tank's logged
hits and heals; nothing of route pull 26 stands on it (`pack` puts the reference's hits back); Rallying Cry 17%; Frenzied Regeneration one charge in 36 s, also in Cat Form at half
health; Barkskin and Survival Instincts with Oakskin (../i1903ft); Spirit Link Totem 15% less damage. The four others' hits and healing rule are i1903fh's. Key levels scale hits by 1.1."""
import os, random, sys
from collections import Counter, defaultdict
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.join(HERE, "..", "i1903fh")]
import importlib.util as _u
_s = _u.spec_from_file_location("replay_fh", os.path.join(HERE, "..", "i1903fh", "replay.py")); fh = _u.module_from_spec(_s); _s.loader.exec_module(fh)
import tank as T
from tank import Tank, rules, PB, CI, BOB, FB, NIU, POT, STONE
fh.PACK = False; fh.logged = lambda *a, **k: [];   # the pack hits only the tank, whose hits are drawn here
POOL, OTHERS, N = fh.POOL, fh.OTHERS, fh.LEN["nal"]
fh.SHARE["maul"]["Druid"] = (.78, .30); fh.SHARE["ons"]["Druid"] = (.18, .10); fh.SHARE["fury"]["Druid"] = (.84, .52)       # Oakskin: Barkskin 30%, Survival Instincts 60%
RAID = [("SLT", 18), ("RC", 18), ("HTT", 43), ("SLT", 211), ("RC", 211), ("HTT", 183)]
SLAMS = [t for k in range(4) for t in (5 + 65 * k + 23, 5 + 65 * k + 48) if t < N]
ONSLAUGHTS = [t for k in range(4) for t in (5 + 65 * k + 16, 5 + 65 * k + 41) if t < N]
SWING, SLAM, ONS, ECHO, DODGE = 1629e3, 3547e3, 321e3, 377e3, .65          # after armor and Versatility, before Stagger (nal_24.json); our dodge at 1-3 attackers (../i1903fd)
def pack_hits():
    """The carried pack's hits on the +24 reference tank: Beasttamers, Saberfangs, Mystic."""
    f = fh.Fight("nal", 24); out = []
    for e in f.ev["DamageTakenF"]:
        if e["type"] != "damage" or e["targetID"] != f.tank or not 0 <= f.t(e) <= N or f.name(e.get("sourceID")) not in ("Bonded Beasttamer", "Loyal Saberfang", "Stormbound Mystic"): continue
        fb = "120954" in (e.get("buffs") or ""); out.append((f.t(e), ((e.get("amount") or 0) + (e.get("absorbed") or 0)) / (.8 if fb else 1), True, f.name(e["sourceID"])))
    return [h for h in out if h[1] > 0]
def tank_hits(rng, blocked=.57, swing=1.0):
    ev = []
    def swings(ts):
        for t in ts:
            if t < N and rng.random() >= DODGE: ev.append((t + rng.uniform(-.3, .3), SWING * swing * rng.uniform(.95, 1.05), True, "swing"))
    swings((.3, 2.3, 4.3))
    for k in range(4):
        c = 5 + 65 * k; swings((c + 6, c + 8, c + 31, c + 33) + ((66, 68) if k == 0 else (c + 66,)))
        for a in (c + 16, c + 41): ev += [(a + i, ONS, False, "Overwhelming Onslaught") for i in range(3)]
        for a in (c + 23, c + 48): ev.append((a, SLAM * rng.uniform(.99, 1.01), True, "Forceful Slam"))
        for i in range(6 if k == 0 else 12):
            if rng.random() < blocked: ev.append((c + 54.4 + i, ECHO, False, "Echoing Fury"))
    return sorted(e for e in ev if e[0] < N)
def fight(rng, plan, scale=1.0, key=24, pack=None, raid=RAID, cat=True, **tk):
    """Returns ([(time, member, what hit last)], the tank)."""
    k0 = 1.1 ** (key - 24); th = [(t, s * k0, a, n) for t, s, a, n in tank_hits(rng) + (pack or [])]; th.sort(); ti = 0
    ev = sorted((t, m, a * k0) for t, m, a, _ in fh.ours("nal", rng, False, True, False, True) if m != "Monk"); i = 0
    tank = Tank(heal=scale, **tk); hp = {m: POOL[m] for m in OTHERS}; cap = dict(hp); dead = []; t = 0.0; dt = .1; bear = hold = fr = -1.0; frReady = 0.0
    marks = [e[0] for e in ev if e[1] == "Druid" and e[2] > 250e3]; low = {m: 1.0 for m in OTHERS}
    while t < N:
        t = round(t + dt, 1); slt = any(a <= t < a + 6 for k, a in raid if k == "SLT"); rc = any(a <= t < a + 10 for k, a in raid if k == "RC"); htt = any(a <= t < a + 10 for k, a in raid if k == "HTT")
        for m in list(hp):
            if m == "Druid" and t > bear and any(0 < x - t <= 1.0 for x in marks) and sum(e[2] for e in ev[i:i + 40] if e[1] == m and e[0] - t < 1.4) > POOL[m] * (.2 if hp[m] < POOL[m] * .6 else .6): bear = t + 2.5; hold = t + .9
            new = POOL[m] * (1.17 if rc else 1.0) * (1.25 if m == "Druid" and t < bear else 1.0)
            if new != cap[m]: hp[m] *= new / cap[m]; cap[m] = new
        r = 1.17 if rc else 1.0
        if r != tank.rally and not tank.dead: tank.hp *= r / tank.rally; tank.rally = r
        tank.shield = .85 if slt else 1.0; now = []
        while ti < len(th) and th[ti][0] <= t: now.append(th[ti][1:]); ti += 1
        alive = tank.dead is None; tank.step(t, now, plan)
        if alive and tank.dead: dead.append((tank.dead[0], "Monk", tank.dead[1]))
        while i < len(ev) and ev[i][0] <= t:
            _, m, a = ev[i]; i += 1
            if m in hp:
                hp[m] -= a * (.85 if slt else 1); low[m] = min(low[m], hp[m] / cap[m])
                if hp[m] <= 0: del hp[m]; dead.append((t, m, round(a / 1e3)))
        if "Druid" in hp:
            if t >= frReady and t > fr and ((bear > t > hold and hp["Druid"] < .7 * cap["Druid"]) or (cat and hp["Druid"] < .5 * cap["Druid"])): frReady = t + 36; fr = t + 4
            if t < fr: hp["Druid"] = min(cap["Druid"], hp["Druid"] + cap["Druid"] * .115 * dt)
        if hp:
            miss = {m: max(0.0, 1 - hp[m] / cap[m]) for m in hp}; mean = sum(miss.values()) / len(hp); root = sum(v ** .5 for v in miss.values())
            if root:
                h = fh.NEED[False][sum(mean >= x for x in (.15, .30, .45, .60))] * scale * dt * (1.0 if "Shaman" in hp else .3)
                for m in hp: hp[m] = min(cap[m], hp[m] + h * miss[m] ** .5 / root)
        if "Shaman" not in hp: tank.others = [0.0] * 6
        if htt:
            for m in hp: hp[m] = min(cap[m], hp[m] + 2.3e6 / 5 / 10 * dt)
            if not tank.dead: tank.gain(2.3e6 / 5 / 10 * dt)
        if slt and hp and not tank.dead:
            s = (sum(hp.values()) + tank.hp) / (sum(cap[m] for m in hp) + tank.cap())
            for m in hp: hp[m] = cap[m] * s
            tank.hp = tank.cap() * s
    return dead, tank, low
def before(s):
    """The build before this branch: the timeline walks a hit in full, Stagger included, so every Forceful Slam is `deadly_by_ability` and Fortifying Brew goes out ahead of the first one it is ready for."""
    return rules(s, deadly=any(0 < a - s.t <= 1.5 for a in SLAMS))
def row(name, plan, scale, key, draws=200, seed=1903, **kw):
    rng = random.Random(seed); first = Counter(); who = Counter(); when = Counter(); what = Counter(); n = 0; lows = []; tl = []; notes = Counter()
    for _ in range(draws):
        dead, tank, low = fight(rng, plan, scale, key, **kw); tl.append(tank.low)
        if dead: n += 1; first[dead[0][1]] += 1; when[int(dead[0][0] // 10) * 10] += 1
        for t, m, w in dead: who[m] += 1
        for t, m, w in dead:
            if m == "Monk":
                last = Counter()
                for u, nme, a in tank.recent: last[nme] += a
                what["+".join(k for k, _ in last.most_common(2))] += 1; notes.update([f"{k} {'ready' if (tank.ready[k] <= 0) else 'spent'}" for k in (FB, POT)] + [f"PB {int(tank.pb)}", f"CI {int(tank.cic)}{' up' if tank.ci > 0 and tank.t < tank.ci_to else ''}"])
    tl.sort(); return dict(name=name, scale=scale, key=key, lost=n / draws, tank=who["Monk"] / draws, first=dict(first.most_common()), who=dict(who), when=dict(when.most_common(4)), what=dict(what.most_common(3)), notes=dict(notes.most_common(8)), low=(tl[len(tl) // 2], tl[len(tl) // 20]))
def show(r): print(f"  {r['name']:<46} +{r['key']} x{r['scale']:<4} lost {r['lost']:5.1%} tank {r['tank']:5.1%} first {r['first']} at {r['when']}; tank by {r['what']} {r['notes']}; tank's lowest median {r['low'][0]:.0%}, 5th percentile {r['low'][1]:.0%}", flush=True)
def table(jobs, workers=None):
    """[(row's args, its keywords)] in parallel, printed in order."""
    import multiprocessing as mp
    with mp.get_context("fork").Pool(workers) as p:
        out = []
        for r in p.imap(_job, jobs): show(r); out.append(r)
    return out
def _job(j): return row(*j[0], **j[1])
