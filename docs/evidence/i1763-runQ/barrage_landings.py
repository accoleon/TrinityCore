#!/usr/bin/env python3
"""Each Possession Barrage burst of one pull: the target's distance from Nek'zali's launch spot (the logged flight) and
the nearest other bot at the burst, from the bots' own event positions (each bot's last positioned event within 1.5 s
before the burst). Usage: barrage_landings.py <bots-events.sqlite> <encounter id> <Server.log> <instance tag, e.g. i3>"""
import math, re, sqlite3, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
o, e = db.execute("select opened_ms, ended_ms from encounter where id=?", (int(sys.argv[2]),)).fetchone()
names = dict(db.execute("select guid, name from bot"))
burst = re.compile(r"\[3470 t=([0-9.]+)s " + sys.argv[4] + r"\] Possession Barrage burst on (\w+): echo flew ([0-9.]+) yd, 0\.\d yd from the impact, (\d+)%")
for line in open(sys.argv[3], errors="replace"):
    m = burst.search(line)
    if not m:
        continue
    t, target, flew, pct = float(m[1]), m[2], float(m[3]), m[4]
    at = o + int(t * 1000)
    rows = db.execute("select guid, x, y, max(t) from event where t between ? and ? and x is not null group by guid", (at - 1500, at)).fetchall()
    pos = {names.get(g, g): (x, y) for g, x, y, _ in rows}
    if target not in pos:
        print(f"t={t:.1f} {target}: no position")
        continue
    tx, ty = pos[target]
    near = min(((math.hypot(x - tx, y - ty), n) for n, (x, y) in pos.items() if n != target), default=(-1, '-'))
    print(f"t={t:.1f}s target {target}: echo flew {flew:.1f} yd from Nek'zali ({pct}%), nearest other bot {near[1]} {near[0]:.1f} yd")
