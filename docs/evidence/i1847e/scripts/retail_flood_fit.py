"""Fit retail Vile Flood per fight from i1847b's positions.json: each 1294605 tick with a position gives the bearing from
Vexhul's flood point (611.5, -0.3, Vexhul's own position on its events in the window) to the victim; the bearings are
unwrapped in time and fit by least squares (bearing = b0 + rate * (t - 172.5)). Prints direction, rate, start bearing,
the residual spread (half-width of the beam as seen by victims), reach (farthest victim), players hit, damage per player
present, and the start bearing against the bearing to the nearest-to-Vexhul tank-ish target at 172.5 s."""
import json, sys, math, statistics
d = json.load(open(sys.argv[1]))
CX, CY = 611.5, -0.3
def gx(e): return e["y"] / 100.0
def gy(e): return e["x"] / 100.0
rows = []
for f in d:
    t0 = f["t0"]
    flood = [e for e in f["enemy_casts"] if e.get("abilityGameID") == 1294293]
    start = (flood[0]["timestamp"] - t0) / 1000 + 4.0 if flood else 172.5
    ticks = sorted([e for e in f["dmg"] if e.get("abilityGameID") == 1294605], key=lambda e: e["timestamp"])
    pts = [((e["timestamp"] - t0) / 1000 - start, math.atan2(gy(e) - CY, gx(e) - CX), math.hypot(gx(e) - CX, gy(e) - CY)) for e in ticks if "x" in e]
    players = {e["targetID"] for e in f["dmg"] if e.get("resourceActor") == 2 and e.get("type") == "damage" and e.get("targetID", -1) > 0}
    victims = {e["targetID"] for e in ticks}
    total = sum(e.get("amount", 0) + e.get("absorbed", 0) for e in ticks)
    if len(pts) < 3:
        print(f"{f['code']}#{f['fight']}: {len(pts)} positioned ticks, victims {len(victims)}, damage {total}")
        continue
    # unwrap by time order
    un = []
    prev = None
    for t, b, r in pts:
        if prev is not None:
            while b - prev > math.pi: b -= 2 * math.pi
            while b - prev < -math.pi: b += 2 * math.pi
        un.append((t, b, r)); prev = b
    ts = [p[0] for p in un]; bs = [p[1] for p in un]
    mt, mb = statistics.mean(ts), statistics.mean(bs)
    rate = sum((t - mt) * (b - mb) for t, b in zip(ts, bs)) / sum((t - mt) ** 2 for t in ts)
    b0 = mb - rate * mt
    res = [b - (b0 + rate * t) for t, b in zip(ts, bs)]
    span = (min(ts), max(ts))
    print(f"{f['code']}#{f['fight']}: flood {start:.2f}-{start+14:.2f}; ticks {len(pts)} positioned, t {span[0]:.1f}-{span[1]:.1f} s; "
          f"direction {'counter-clockwise' if rate > 0 else 'clockwise'}, rate {math.degrees(rate):.1f} deg/s, start bearing {math.degrees(b0) % 360:.0f}, "
          f"end bearing {math.degrees(b0 + rate * 14) % 360:.0f}, sweep {math.degrees(rate * 14):.0f}; residual |max| {math.degrees(max(abs(x) for x in res)):.0f} deg "
          f"(p90 {math.degrees(sorted(abs(x) for x in res)[int(0.9 * (len(res) - 1))]):.0f}); reach max {max(p[2] for p in un):.1f} min {min(p[2] for p in un):.1f}; "
          f"victims {len(victims)} of {len(players)}; damage {total} = {total / max(1, len(players)):.0f} per player")
    rows.append((rate, b0, victims, total, players))
if rows:
    print(f"pooled: rate median {math.degrees(statistics.median(abs(r[0]) for r in rows)):.1f} deg/s; directions "
          f"{sum(1 for r in rows if r[0] > 0)} ccw / {sum(1 for r in rows if r[0] < 0)} cw; victims median {statistics.median(len(r[2]) for r in rows)}")

# Beam shape: each positioned tick against its fight's fitted bearing at the tick time: the angle off the beam's line, the
# yards across it (r * sin) and the yards along it (r * cos), pooled over the fights with a full fit.
if len(sys.argv) > 2 and sys.argv[2] == "shape":
    across, angles, along = [], [], []
    for f in d:
        t0 = f["t0"]
        flood = [e for e in f["enemy_casts"] if e.get("abilityGameID") == 1294293]
        if not flood:
            continue
        start = (flood[0]["timestamp"] - t0) / 1000 + 4.0
        ticks = sorted([e for e in f["dmg"] if e.get("abilityGameID") == 1294605 and "x" in e], key=lambda e: e["timestamp"])
        if len(ticks) < 10:
            continue
        pts = [((e["timestamp"] - t0) / 1000 - start, math.atan2(gy(e) - CY, gx(e) - CX), math.hypot(gx(e) - CX, gy(e) - CY)) for e in ticks]
        un, prev = [], None
        for t, b, r in pts:
            if prev is not None:
                while b - prev > math.pi: b -= 2 * math.pi
                while b - prev < -math.pi: b += 2 * math.pi
            un.append((t, b, r)); prev = b
        ts = [p[0] for p in un]; bs = [p[1] for p in un]
        mt, mb = statistics.mean(ts), statistics.mean(bs)
        rate = sum((t - mt) * (b - mb) for t, b in zip(ts, bs)) / sum((t - mt) ** 2 for t in ts)
        b0 = mb - rate * mt
        for t, b, r in un:
            off = b - (b0 + rate * t)
            angles.append(math.degrees(off)); across.append(r * math.sin(off)); along.append(r * math.cos(off))
    def q(v, p): s = sorted(v); return s[int(p * (len(s) - 1))]
    print(f"shape over {len(across)} ticks: angle off line p05 {q(angles,.05):.1f} p50 {q(angles,.5):.1f} p95 {q(angles,.95):.1f} deg; "
          f"yards across p05 {q(across,.05):.1f} p50 {q(across,.5):.1f} p95 {q(across,.95):.1f} min {min(across):.1f} max {max(across):.1f}; "
          f"yards along min {min(along):.1f} p50 {q(along,.5):.1f} p95 {q(along,.95):.1f} max {max(along):.1f}")
    for lo, hi in ((20, 35), (35, 45), (45, 55), (55, 75)):
        sel = [a for a, l in zip(across, along) if lo <= l < hi]
        if sel:
            print(f"  along {lo}-{hi} yd: {len(sel)} ticks, across min {min(sel):.1f} max {max(sel):.1f}, |across| p90 {q([abs(x) for x in sel], .9):.1f}")
