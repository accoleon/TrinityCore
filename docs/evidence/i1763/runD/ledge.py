import sqlite3, math, sys, collections
db = sqlite3.connect("file:/home/accoleon/wowmidnight/stacks/active/i1763rd/logs/worldserver/bots-events.sqlite?mode=ro", uri=True)
W = (205.824, -0.182)
def ledge(x, y, z):
    d = math.hypot(x - W[0], y - W[1]); a = math.degrees(math.atan2(y - W[1], x - W[0])) % 360
    return z > 527 and 54 <= d <= 82 and not (160 <= a <= 200)
since = sys.argv[1] if len(sys.argv) > 1 else "0"
rows = db.execute("SELECT e.t, b.name, e.x, e.y, e.z FROM event e LEFT JOIN bot b ON b.guid=e.guid WHERE e.map=3004 AND e.x IS NOT NULL AND e.t >= ? ORDER BY e.t", (int(since),)).fetchall()
by = collections.defaultdict(list)
for t, n, x, y, z in rows: by[n].append((t, ledge(x, y, z), x, y, z))
print(f"events on map 3004 with a position since {since}: {len(rows)}; bots {len(by)}")
worst = 0
for n, ev in by.items():
    start = None
    for t, on, x, y, z in ev:
        if on and start is None: start = (t, x, y, z)
        if not on and start is not None:
            dur = (t - start[0]) / 1000.0; worst = max(worst, dur)
            print(f"  {n}: on the outer ledge from t={start[0]} at ({start[1]:.1f},{start[2]:.1f},{start[3]:.1f}) for {dur:.1f} s (next off-ledge event at ({x:.1f},{y:.1f},{z:.1f}))")
            start = None
    if start is not None:
        print(f"  {n}: on the outer ledge from t={start[0]} at ({start[1]:.1f},{start[2]:.1f},{start[3]:.1f}), still at its last event t={ev[-1][0]}")
print(f"longest ledge stay: {worst:.1f} s")
