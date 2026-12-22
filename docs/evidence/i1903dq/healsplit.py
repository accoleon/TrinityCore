#!/usr/bin/env python3
"""Splits the healer's gap into demand (health missing in the party) and response (what the healer did while a member was hurt).

Usage: healsplit.py DB[:RUN,..] [--run-to S] [--below 80] [--ref-end S] [--rows]
Window: ours the key start to the first wipe (at most --run-to s); the reference (mplus-ref 26582959) 0 to --ref-end s.
Grid 0.1 s over the in-combat time (party damage done or taken within 3 s). Health per member: ours Combat.damage.taken `hp` and
Combat.heal.done `target_hp_pct`; the reference the resources on DamageTaken, Healing and Casts events.
A "hurt" step has a living member under --below percent. The healer's state in each step comes from its casts (ours
Combat.rotation.cast_verified/unverified at t - read_ms, the reference begincast/cast): heal, damage, dispel or utility while the
cast or its global cooldown runs, `cancelled` before a cancelled cast; else idle, moving (over 1.5 yd/s) or standing.
Effective healing: the healer's own spells and totems (ours heal.done of its guid, the reference's by owner)."""
import bisect, statistics, sys
from collections import Counter, defaultdict
from importlib.machinery import SourceFileLoader
from importlib.util import module_from_spec, spec_from_loader
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.dont_write_bytecode = True
L = SourceFileLoader("mpc", str(ROOT / "tools/mplus-compare/mplus-compare"))
spec = spec_from_loader("mpc", L); m = module_from_spec(spec); sys.modules["mpc"] = m; L.exec_module(m)

def opt(n, d):
    return float(sys.argv[sys.argv.index(n) + 1]) if n in sys.argv else d
BELOW, RUN_TO, REF_END = opt("--below", 80.0), opt("--run-to", 1e9), opt("--ref-end", 270.0)
HEAL = {1064, 77472, 8004, 61295, 73685, 5394, 1267068, 444995, 98008, 108280, 73920, 114052, 1267089}
DMG = {188443, 188196, 51505, 470411, 188389}
OFFGCD = {378081, 108271, 79206, 108287, 57994, 33697, 2825}
TICKS = {124255}
LONG = {1064, 77472, 8004, 188443, 188196, 51505}

def kind(s):
    return "heal" if s in HEAL else "damage" if s in DMG else "dispel" if s == 77130 else "utility"

def measure(t0, t1, hp, dead, combat, taken, heals, casts, pos, healer, members):
    """All times s. hp {m: [(t, pct)]}, dead {m: [(t, alive bool)]}, casts [(start, end, kind, spell)], pos [(t, x, y)]."""
    r = Counter(); step = 0.1
    combat.sort(); casts.sort(); pos.sort()
    cst = [c[0] for c in casts]; pt = [p[0] for p in pos]
    keys = {k: [x[0] for x in v] for k, v in hp.items()}
    def at(k, t):
        i = bisect.bisect_right(keys[k], t) - 1
        return hp[k][i][1] if i >= 0 else 100.0
    n = int((t1 - t0) / step); state = []
    for i in range(n):
        t = t0 + i * step
        j = bisect.bisect_left(combat, t - 3)
        if j >= len(combat) or combat[j] > t + 3:
            state.append(None); continue
        h = {k: at(k, t) for k in members if k in hp}
        alive = {k: v for k, v in h.items() if v > 0}
        r["combat"] += step
        hurt = [k for k, v in alive.items() if v < BELOW]
        r["missing"] += step * sum(100 - v for v in alive.values())
        if h.get(healer, 100) <= 0:
            r["healer_dead"] += step; state.append("dead"); continue
        state.append("hurt" if hurt else "well")
        k = bisect.bisect_right(cst, t) - 1
        st = None
        for q in range(max(0, k - 2), k + 1):
            if casts[q][0] <= t < casts[q][1]:
                st = casts[q][2]
        if st is None:
            a, b = bisect.bisect_left(pt, t - 0.5), bisect.bisect_right(pt, t + 0.5)
            sp = 0
            if b - a >= 2 and pos[b-1][0] - pos[a][0] > 0.2:
                sp = ((pos[b-1][1] - pos[a][1]) ** 2 + (pos[b-1][2] - pos[a][2]) ** 2) ** .5 / (pos[b-1][0] - pos[a][0])
            st = "idle moving" if sp > 1.5 else "idle standing"
        tag = "hurt" if hurt else "well"
        r[tag] += step; r[tag + " " + st] += step
        if len(hurt) >= 2: r["hurt2"] += step
        r["hurt_members"] += step * len(hurt)
        if hurt: r["hurt_missing"] += step * sum(100 - v for v in alive.values())
    def add(ev, name):
        for t, a in ev:
            i = int((t - t0) / step)
            if 0 <= i < n and state[i]:
                r[name] += a; r[name + " " + state[i]] += a
    add(taken, "taken"); add(heals, "heal")
    for s, e, k, sp in casts:
        i = int((s - t0) / step)
        if 0 <= i < n and state[i]:
            r["cast %s %d" % (state[i], sp)] += 1
    return r

def ours(P):
    o = P.db; t0 = P.start; t1 = min(P.wipes[:1] + [P.last, P.start + RUN_TO * 1000]); g = list(P.members)
    T = lambda t: (t - t0) / 1000
    H = P.by_role("healer")[0]; name = {v["name"]: k for k, v in P.members.items()}
    hp, taken, heals, combat = defaultdict(list), [], [], []
    for t, gg, d in o.rows(g, "damage", "taken", t0, t1, P.run):
        hp[gg].append((T(t), 0.0 if d.get("killed") else 100 * d["hp"] / d["max_hp"]))
        if d.get("spell") not in TICKS and d.get("source_entry"):
            combat.append(T(t))
        taken.append((T(t), d.get("health_removed") or 0))
    for t, gg, d in o.rows(g, "damage", "done", t0, t1, P.run):
        combat.append(T(t))
    for t, gg, d in o.rows(g, "heal", "done", t0, t1, P.run):
        k = name.get(d.get("target"))
        if k and d.get("target_max_hp"):
            hp[k].append((T(t), d["target_hp_pct"]))
        if gg == H and k:
            heals.append((T(t), d.get("effective") or 0))
    for v in hp.values(): v.sort(key=lambda x: x[0])
    raw = []; cancel = []
    for t, gg, d in o.rows([H], "rotation", ("cast_verified", "cast_unverified"), t0, t1 + 3000, P.run):
        if d.get("why") == "cancelled_by_core": cancel.append((T(t), d["spell"])); continue
        if d.get("why") in m.NOT_CAST: continue
        raw.append((T(t - (d.get("read_ms") or 0)), d["spell"]))
    raw.sort(); casts = []
    starts = sorted([x[0] for x in raw if x[1] not in OFFGCD] + [c[0] for c in cancel])
    for t, s in raw:
        if s in OFFGCD: casts.append((t, t, "utility", s)); continue
        nx = next((x for x in starts if x > t + 0.05), 1e9)
        casts.append((t, min(nx, t + (1.35 if s in LONG else 1.0)), kind(s), s))
    for t, s in cancel:
        pe = max([c[1] for c in casts if c[0] < t - 0.05] or [0])
        casts.append((max(pe, t - 1.35), t, "cancelled", s))
    pos = [(T(t), x, y) for t, x, y in o.q("select t,x,y from event where run_id=? and guid=? and t between ? and ? and x is not null and x<>0", P.run, H, t0, t1)]
    return measure(0, T(t1), hp, None, combat, taken, heals, casts, pos, H, g), T(t1)

def reference():
    ref = m.resolve_ref("26582959", m.WclCache(m.runtime_root() / "cache/warcraftlogs"))
    pl = ref.players(); own = ref.owner(); H = ref.by_role("healer")[0]; lo, hi = 0.0, REF_END
    hp, taken, heals, combat = defaultdict(list), [], [], []
    dt = ref.events("DamageTaken", "Friendlies", lo, hi); hl = ref.events("Healing", "Friendlies", lo, hi)
    cs = ref.events("Casts", "Friendlies", lo, hi)
    for ev in ref.events("DamageDone", "Friendlies", lo, hi, check=False): combat.append(ref.fs(ev["timestamp"]))
    for ev in dt + hl + cs:
        ra = ev.get("resourceActor"); who = ev.get("targetID") if ra == 2 else ev.get("sourceID") if ra == 1 else None
        if who in pl and ev.get("maxHitPoints"): hp[who].append((ref.fs(ev["timestamp"]), 100 * ev["hitPoints"] / ev["maxHitPoints"]))
    for v in hp.values(): v.sort(key=lambda x: x[0])
    for ev in dt:
        if ev["type"] == "damage" and ev.get("targetID") in pl:
            taken.append((ref.fs(ev["timestamp"]), ev.get("amount", 0))); combat.append(ref.fs(ev["timestamp"]))
    for ev in hl:
        if ev["type"] == "heal" and ev.get("targetID") in pl and own.get(ev.get("sourceID"), ev.get("sourceID")) == H:
            heals.append((ref.fs(ev["timestamp"]), ev.get("amount", 0)))
    casts, beg, last = [], {}, {}
    for ev in cs:
        if ev.get("sourceID") != H: continue
        t, s = ref.fs(ev["timestamp"]), ev["abilityGameID"]
        if ev["type"] == "begincast": beg[s] = t
        elif ev["type"] == "cast":
            if t - last.get(s, -9) < 0.25: continue
            last[s] = t
            b = beg.pop(s, None)
            if s in OFFGCD or s not in HEAL | DMG | {77130}: casts.append((t, t, "utility", s))
            elif b is not None and t - b < 3: casts.append((b, max(t, b + 1.0), kind(s), s))
            else: casts.append((t, t + 1.0, kind(s), s))
    pos = [(p[0], p[1], p[2]) for p in ref.positions().get(f"{H}.0", []) if lo <= p[0] <= hi]
    return measure(lo, hi, hp, None, combat, taken, heals, casts, pos, H, list(pl)), hi

ST = ["heal", "damage", "dispel", "utility", "cancelled", "idle moving", "idle standing"]
def row(label, r):
    c, h = r["combat"], r["hurt"] or 1e-9
    f = lambda x: f"{x/1000:.0f}k"
    return [label, f"{c:.0f}", f"{r['hurt']/c:.2f}", f"{r['hurt2']/c:.2f}", f"{r['missing']/c:.0f}", f"{r['hurt_missing']/h:.0f}", f(r["taken"]/c), f(r["heal"]/c),
            f(r["heal hurt"]/h), f(r["heal well"]/(r["well"] or 1e-9)), f"{r['healer_dead']/c:.2f}"] + [f"{r['hurt '+s]/h:.2f}" for s in ST]

def main():
    P = []
    for a in sys.argv[1:]:
        if a.startswith("--") or ".sqlite" not in a: continue
        P += m.Ours(a).parties(24)
    out = []; tot = Counter(); med = []
    for p in P:
        r, e = ours(p)
        if r["combat"] < 5: continue
        tot.update(r); med.append(r); out.append(row(f"{p.run} {p.suffix} {e:.0f}s", r))
    rr, _ = reference()
    head = ["side", "combat s", "hurt share", "2+ hurt", "missing %", "missing % (hurt)", "removed/s", "heal/s", "heal/s hurt", "heal/s well", "healer dead"] + ST
    rows = [row("reference", rr), row(f"ours pooled ({len(med)})", tot)] + (out if "--rows" in sys.argv else [])
    print("| " + " | ".join(head) + " |\n|" + "---|" * len(head))
    for x in rows: print("| " + " | ".join(x) + " |")
    print("\nHealer casts per minute of hurt time / of well time (reference; ours)\n")
    sp = {int(k.split()[2]) for r in (rr, tot) for k in r if k.startswith("cast ")}
    N = m.Spells() if hasattr(m, "Spells") else None
    print("| spell | ref hurt | ours hurt | ref well | ours well |\n|---|---|---|---|---|")
    for s in sorted(sp, key=lambda s: -(rr[f"cast hurt {s}"] + tot[f"cast hurt {s}"] / 10)):
        v = [60 * r[f"cast {t} {s}"] / (r[t] or 1e-9) for t in ("hurt", "well") for r in (rr, tot)]
        if max(v) >= 0.3: print(f"| {s} | " + " | ".join(f"{x:.1f}" for x in v) + " |")
if __name__ == "__main__":
    main()
