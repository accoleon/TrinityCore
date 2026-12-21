#!/usr/bin/env python3
"""The first gather's stand per party from Group.pull.stand_pack (every 0.5 s), in the shape of mplus-compare tank-position:
the tank's speed and direction against its facing, the pack within 30 / 8 yd, behind, spread; Starvation Effigy distance and
time to die, Insatiable Hunger casts begun/completed, Spirit of Hunger and Earthwhisper Tender distances; kills and deaths.

Definitions copied from tools/mplus-compare (tank_motion, pack_around, phase_summary): speed and direction from the tank's
samples at t-0.5 and t+0.5 (span 0.3-2 s), a speed over 30 yd/s is a gap, direction only above 1 yd/s (0 forward, +-90
strafe, 180 back; forward under 45 deg, back over 135); creatures alive within 30 yd; close = within 8 yd; behind = close and
over 90 deg off facing; spread = mean distance to the centroid of the creatures within 30 yd. `spread_mob` leaves the
immobile creatures (kind i) out. Usage: stand.py DB RUN [--chain N] [--skip SFX,...]"""
import collections, json, math, sqlite3, statistics, sys

db, run = sys.argv[1], int(sys.argv[2])
CHAIN = int(sys.argv[sys.argv.index("--chain") + 1]) if "--chain" in sys.argv else 12
SKIP = set(sys.argv[sys.argv.index("--skip") + 1].split(",")) if "--skip" in sys.argv else set()
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
EFFIGY, SPIRIT, TENDER = 245567, 245855, 241814


def rel_deg(rad):
    return (math.degrees(rad) + 180) % 360 - 180


def med(v):
    v = [x for x in v if x is not None]
    return statistics.median(v) if v else None


def fmt(x, d=1):
    return "-" if x is None else f"{x:.{d}f}"


names = {g: n for g, n in c.execute("select guid,name from bot")}
rows = collections.defaultdict(list)
for g, t, p in c.execute("select guid,t,payload from event where run_id=? and type='stand_pack' order by t", (run,)):
    d = json.loads(p)
    if d["chain"] != CHAIN:
        continue
    d["t"] = t
    rows[g].append(d)

parties = {}
for g, rs in rows.items():
    sfx = names.get(g, "?")[6:]
    if sfx in SKIP:
        continue
    stand = [r for r in rs if r["stand"]]
    if not stand:
        continue
    st = stand[0]["t"] - stand[0]["s"] * 1000
    samples = []
    for r in rs:
        units = []
        for u in filter(None, r["units"].split(";")):
            f = u.split(":")
            units.append((int(f[0]), float(f[1]), float(f[2]), int(f[3]), f[4] if len(f) > 4 else "c"))
        samples.append({"t": (r["t"] - st) / 1000, "x": r["tank_x"], "y": r["tank_y"], "o": r["tank_o"], "hp": r["tank_hp_pct"],
                        "units": units, "step": r.get("step", "")})
    parties[sfx] = {"guid": g, "stand_t": st, "samples": samples}


def near(samples, t, tol=0.6):
    best = min(samples, key=lambda s: abs(s["t"] - t), default=None)
    return best if best and abs(best["t"] - t) <= tol else None


def motion(samples, t):
    a, b, f = near(samples, t - 0.5, 1.0), near(samples, t + 0.5, 1.0), near(samples, t)
    if not a or not b or not f or not 0.3 <= b["t"] - a["t"] <= 2.0:
        return None, None
    v = math.hypot(b["x"] - a["x"], b["y"] - a["y"]) / (b["t"] - a["t"])
    if v > 30:
        return None, None
    if v < 1:
        return v, None
    return v, rel_deg(math.atan2(b["y"] - a["y"], b["x"] - a["x"]) - f["o"])


def around(s, mobile_only=False):
    near30 = [u for u in s["units"] if math.dist(u[1:3], (s["x"], s["y"])) <= 30 and (not mobile_only or u[4] != "i")]
    if not near30:
        return 0, 0, 0, None
    cx, cy = sum(u[1] for u in near30) / len(near30), sum(u[2] for u in near30) / len(near30)
    w8 = [u for u in near30 if math.dist(u[1:3], (s["x"], s["y"])) <= 8]
    behind = sum(1 for u in w8 if abs(rel_deg(math.atan2(u[2] - s["y"], u[1] - s["x"]) - s["o"])) > 90)
    return len(near30), len(w8), behind, sum(math.dist(u[1:3], (cx, cy)) for u in near30) / len(near30)


def cls(d):
    return "forward" if abs(d) < 45 else "back" if abs(d) > 135 else "strafe"


print(f"run {run} chain {CHAIN}: {len(parties)} parties ({', '.join(sorted(parties))})\n")
print("== Per party, the stand's first 30 s (reference: stand yd/s 2.14, strafe 51% back 44%, behind 2.6, 90% within 8 at +8.8 s, spread +4/+8 5.45/4.51)")
print("party  stand_yd/s  moving  fwd%  strafe%  back%  behind  pack30  s_to_90%_w8  w8+4/+8/+12   spread+0/+4/+8/+12   spread_mob+4/+8/+12  net_yd_0-10s")
pooled = collections.defaultdict(list)
per_off = collections.defaultdict(lambda: collections.defaultdict(list))
for sfx, P in sorted(parties.items()):
    S = P["samples"]
    st = [s for s in S if 0 <= s["t"] <= 30]
    mv, speeds, behind = [], [], []
    for s in st:
        v, d = motion(S, s["t"])
        if v is not None:
            speeds.append(v)
        if d is not None:
            mv.append(cls(d))
        behind.append(around(s)[2])
    pack = max((around(s)[0] for s in st), default=0)
    t90 = next((s["t"] for s in st if pack and around(s)[1] >= 0.9 * pack), None)
    def at(off, mob=False):
        s = near(S, off, 0.3)
        return around(s, mob) if s else None
    w8 = [at(o) for o in (4, 8, 12)]
    sp = [at(o) for o in (0, 4, 8, 12)]
    spm = [at(o, True) for o in (4, 8, 12)]
    a, b = near(S, 0, 0.3), near(S, 10, 0.3)
    net = math.hypot(b["x"] - a["x"], b["y"] - a["y"]) if a and b else None
    share = lambda k: (100 * mv.count(k) / len(mv)) if mv else None
    print(f"{sfx:5s} {fmt(med(speeds),2):>9s} {len(mv):7d} {fmt(share('forward'),0):>5s} {fmt(share('strafe'),0):>7s} {fmt(share('back'),0):>6s} "
          f"{fmt(statistics.mean(behind) if behind else None):>7s} {pack:6d} {fmt(t90):>11s}   "
          f"{'/'.join(f'{x[1]}/{x[0]}' if x else '-' for x in w8):>14s}   {'/'.join(fmt(x[3]) if x else '-' for x in sp):>18s}   "
          f"{'/'.join(fmt(x[3]) if x else '-' for x in spm):>14s}   {fmt(net)}")
    pooled["speed"].append(med(speeds)); pooled["t90"].append(t90)
    for k in ("forward", "strafe", "back"):
        pooled[k].append(share(k))
    pooled["behind"].append(statistics.mean(behind) if behind else None)
    for o, x in zip((4, 8, 12), w8):
        pooled[f"w8frac{o}"].append(x[1] / x[0] if x and x[0] else None)
    for o, x in zip((0, 4, 8, 12), sp):
        pooled[f"spread{o}"].append(x[3] if x else None)
    for o, x in zip((4, 8, 12), spm):
        pooled[f"spreadmob{o}"].append(x[3] if x else None)
    for s in S:
        if -2 <= s["t"] <= 30 and abs(s["t"] * 2 - round(s["t"] * 2)) < 0.2:
            n30, n8, bh, spr = around(s)
            v, d = motion(S, s["t"])
            per_off[round(s["t"] * 2) / 2]["row"].append((v, d, n30, n8, bh, spr))
print("\npooled medians: stand yd/s %s; fwd/strafe/back %% %s/%s/%s; behind %s; s to 90%% w8 %s (%d of %d parties reach it)" % (
    fmt(med(pooled["speed"]), 2), fmt(med(pooled["forward"]), 0), fmt(med(pooled["strafe"]), 0), fmt(med(pooled["back"]), 0),
    fmt(med(pooled["behind"])), fmt(med(pooled["t90"])), sum(1 for x in pooled["t90"] if x is not None), len(pooled["t90"])))
print("within 8 share +4/+8/+12: %s; spread +0/+4/+8/+12: %s; spread without immobile +4/+8/+12: %s" % (
    "/".join(fmt(med(pooled[f"w8frac{o}"]), 2) for o in (4, 8, 12)), "/".join(fmt(med(pooled[f"spread{o}"])) for o in (0, 4, 8, 12)),
    "/".join(fmt(med(pooled[f"spreadmob{o}"])) for o in (4, 8, 12))))

print("\n== Per 0.5 s, medians over parties (the reference table's columns)")
print("t      parties  yd/s  dir_deg  within30  within8  behind  spread")
for t in sorted(per_off):
    if t > 15:
        break
    r = per_off[t]["row"]
    print(f"{t:+5.1f} {len(r):6d} {fmt(med([x[0] for x in r]),2):>6s} {fmt(med([abs(x[1]) for x in r if x[1] is not None]),0):>7s} "
          f"{fmt(med([x[2] for x in r]),0):>8s} {fmt(med([x[3] for x in r]),0):>8s} {fmt(med([x[4] for x in r]),0):>7s} {fmt(med([x[5] for x in r])):>7s}")

print("\n== Starvation Effigy 245567 (reference: appears at stand +7 s 6.7 yd from the tank, 2.2 yd at +15 s, dead by +19 s)")
print("party  first_seen_s  yd_first  yd_min  yd_last  seen_s(alive)  last_hp  stack_step")
for sfx, P in sorted(parties.items()):
    seen = collections.OrderedDict()
    for s in P["samples"]:
        for i, u in enumerate(s["units"]):
            if u[0] == EFFIGY:
                key = (round(u[1]), round(u[2]))
                seen.setdefault(key, []).append((s["t"], math.dist(u[1:3], (s["x"], s["y"])), u[3], s["step"]))
    for key, v in seen.items():
        print(f"{sfx:5s} {v[0][0]:+11.1f} {v[0][1]:9.1f} {min(x[1] for x in v):7.1f} {v[-1][1]:8.1f} {v[-1][0]-v[0][0]:13.1f} {v[-1][2]:8d}  "
              f"{','.join(sorted({x[3] for x in v if x[3]}))}")

print("\n== Spirit of Hunger 245855 / Earthwhisper Tender 241814 distance to the tank (median over the creatures and parties)")
print("(reference: the Spirit 2-6 yd throughout, the Tender 2.8-3.3 yd from stand +3 s)")
dist = collections.defaultdict(lambda: collections.defaultdict(list))
for sfx, P in parties.items():
    for s in P["samples"]:
        if 0 <= s["t"] <= 30:
            for u in s["units"]:
                if u[0] in (SPIRIT, TENDER):
                    dist[u[0]][int(s["t"] // 2) * 2].append(math.dist(u[1:3], (s["x"], s["y"])))
print("s     " + "  ".join(f"{e}_med {e}_max {e}_n" for e in (SPIRIT, TENDER)))
for t in range(0, 31, 2):
    print(f"+{t:<3d} " + "  ".join(f"{fmt(med(dist[e][t])):>10s} {fmt(max(dist[e][t]) if dist[e][t] else None):>10s} {len(dist[e][t]):>9d}" for e in (SPIRIT, TENDER)))

print("\n== Insatiable Hunger 1238801 (Starvation Effigy), whole run: begun / completed / not completed")
begun = c.execute("select count(*) from event where run_id=? and type='enemy_cast_begin' and json_extract(payload,'$.spell')=1238801", (run,)).fetchone()[0]
done = c.execute("select count(*) from event where run_id=? and type='enemy_cast' and json_extract(payload,'$.spell')=1238801", (run,)).fetchone()[0]
summ = c.execute("select count(*) from event where run_id=? and type='enemy_cast' and json_extract(payload,'$.spell')=1238760", (run,)).fetchone()[0]
print(f"Effigy summons completed (1238760): {summ}; Insatiable Hunger begun {begun}, completed {done}, not completed {begun - done}")
