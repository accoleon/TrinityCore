#!/usr/bin/env python3
"""Replay of the first Spoiled Supplies channel and the second Ravenous Bellow of our pulls with recorded health, heals and hits.
Supplies: the throws are drawn again (old: 2, 1, 2, 1, 2, 1 at each 1.1 s tick; new: three different members at ticks 1, 3, 5, flying at
20 yd/s), each hit the recorded median of the member's specialization (health removed), its other damage as recorded, the party's recorded healing of
the channel as a pool that goes to the lowest member.
usage: replay.py DB:RUNS [DRAWS]"""
import collections, json, random, statistics as st, sys
import hoardlib as h
random.seed(1903)
con, runs = h.connect(sys.argv[1]); draws = int(sys.argv[2]) if len(sys.argv) > 2 else 4000
SUP = 1234734
# Share of a throw left by the member's rows: Spell Reflection's 20% on waves 1 and 2, Barkskin's 20% on all three.
PRESS = {"Arms": (0.8, 0.8, 1.0), "Feral": (0.8, 0.8, 0.8)}
P = h.pulls(con, runs)
hits = collections.defaultdict(list); state = []
for p in P:
    heal = collections.defaultdict(list)
    for t, pl in con.execute("select t, payload from event where t between ? and ? and subsystem='Combat' and feature='heal' and type='done' and json_extract(payload,'$.effective')>0", (p["start"], p["start"] + 64000)):
        d = json.loads(pl); heal[d["target_guid"]].append((t, d["effective"]))
    own = {g: h.rows(con, g, p["start"], p["start"] + 64000, ["Combat.damage.taken"]) for g in p["members"]}
    thr = [t for g in own for t, *_, d in own[g] if d["spell"] == SUP and t < p["start"] + 40000]
    if not thr: continue
    cast = min(thr) - 1100
    for g, s in p["members"].items():
        dead = min([a for a, q, _ in p["deaths"] if q == g and p["start"] + a * 1000 < cast] or [None], key=lambda v: v or 0)
        for t, *_, d in own[g]:
            if d["spell"] == SUP and d["health_removed"]: hits[s].append(min(d["health_removed"], d["hp"] + d["health_removed"]) / d["max_hp"])
        before = [d for t, *_, d in own[g] if t < cast]
        state.append(dict(p=p, g=g, s=s, cast=cast, dead=dead, own=own[g], heal=heal[f"Player-1-{g:08X}"], before=before))
size = {s: st.median(v) for s, v in hits.items()}
print("median throw after mitigation, share of maximum health:", {s: round(v, 2) for s, v in size.items()})

def health_at(m, when):
    """Share of maximum health at `when`: the last recorded hit's health plus the effective heals since."""
    last = [(t, d) for t, *_, d in m["own"] if t < when]
    if not last: return 1.0, 1.0
    t0, d = last[-1]
    return min(1.0, max(0.0, d["hp"] - 0) / d["max_hp"] + sum(v for t, v in m["heal"] if t0 < t < when) / d["max_hp"]), d["max_hp"]

def throws(rule, alive):
    """[(delay ms, member index, wave)] of one channel."""
    out = []
    for tick in range(1, 7):
        n = (2 if tick % 2 else 1) if rule == "old" else (3 if tick % 2 else 0)
        for i in random.sample(alive, min(n, len(alive))):
            out.append((tick * 1100 + (0 if rule == "old" else 300), i, (tick - 1) // 2))
    return out

def run(rule, press, scale_heal=1.0):
    """The party's effective healing of the channel is a pool at its recorded mean rate; each 200 ms goes to the lowest member."""
    first = collections.Counter(); any_dead = 0; n = 0; hist = collections.Counter(); lows = []
    for pid in sorted({m["p"]["id"] for m in state}):
        ms = [m for m in state if m["p"]["id"] == pid]
        idx = [i for i, m in enumerate(ms) if m["dead"] is None]
        base, pool = [], 0.0
        for m in ms:
            hp, mx = health_at(m, m["cast"])
            base.append((hp, [(t - m["cast"], d["health_removed"] / mx) for t, *_, d in m["own"] if m["cast"] <= t < m["cast"] + 8000 and d["spell"] != SUP]))
            pool += sum(v / mx for t, v in m["heal"] if m["cast"] <= t < m["cast"] + 8000)
        step = pool * scale_heal / 40
        for _ in range(max(1, draws // 27)):
            ev = [list(b[1]) for b in base]; got = collections.Counter()
            for t, i, w in throws(rule, idx):
                q = ms[i]["s"]; got[i] += 1; ev[i].append((t, size.get(q, 0.5) * (PRESS[q][w] if press and q in PRESS else 1.0)))
            for i in idx: hist[got[i]] += 1
            hp = {i: base[i][0] for i in idx}; low = dict(hp); died = None
            for k in range(40):
                for i in list(hp):
                    hp[i] -= sum(v for t, v in ev[i] if k * 200 <= t < (k + 1) * 200); low[i] = min(low[i], hp[i])
                    if hp[i] <= 0:
                        died = died or ms[i]["s"]; del hp[i]
                if hp:
                    i = min(hp, key=hp.get); hp[i] = min(1.0, hp[i] + step)
            n += 1; any_dead += bool(died); lows.append(min(low.values()))
            if died: first[died] += 1
    return any_dead / n, {q: round(c / n, 2) for q, c in first.items()}, {k: round(v / sum(hist.values()), 2) for k, v in sorted(hist.items())}

seen = sum(1 for p in P if any(29 < a < 40 and s in (SUP, 1234846) for a, g, s in p["deaths"][:1]))
print(f"recorded: {seen} of {len({m['p']['id'] for m in state})} pulls have their first death in the first Supplies channel")
for name, rule, press in (("throws as recorded", "old", 0), ("retail waves", "new", 0), ("retail waves + Spell Reflection, Barkskin", "new", 1)):
    r, f, hh = run(rule, press); print(f"supplies  {name:45s} pulls with a death {r:.0%}, first {f}, hits per member {hh}")
for x in (1.25, 1.5, 2.0):
    r, f, _ = run("new", 1, x); print(f"supplies  the last, heals in the channel x{x:<18} pulls with a death {r:.0%}, first {f}")
