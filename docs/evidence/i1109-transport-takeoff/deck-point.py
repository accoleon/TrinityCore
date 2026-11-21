#!/usr/bin/env python3
"""Item 1109 staging helper: the world point of a transport-local deck offset, from Jayson's (guid 18) last two
Travel.transport.aim rows' ship_x/y/z/o, extrapolated AHEAD seconds. Prints `.go xyz X Y Z 571`."""
import json, math, sqlite3, sys, time
db, lx, ly, lz, ahead = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4]), float(sys.argv[5])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
rows = con.execute("SELECT t, payload FROM event WHERE guid=18 AND feature='transport' AND type IN ('aim','boarded','target') "
                   "ORDER BY id DESC LIMIT 2").fetchall()
(t1, p1), (t0, p0) = rows[0], rows[1]
a, b = json.loads(p1), json.loads(p0)
dt = max((t1 - t0) / 1000.0, 0.001)
age = time.time() - t1 / 1000.0
k = (age + ahead) / dt
sx = a["ship_x"] + (a["ship_x"] - b["ship_x"]) * k
sy = a["ship_y"] + (a["ship_y"] - b["ship_y"]) * k
sz = a["ship_z"] + (a["ship_z"] - b["ship_z"]) * k
o = a["ship_o"] + (a["ship_o"] - b["ship_o"]) * k
x = sx + lx * math.cos(o) - ly * math.sin(o)
y = sy + lx * math.sin(o) + ly * math.cos(o)
print(f".go xyz {x:.1f} {y:.1f} {sz + lz:.1f} 571")
print(f"# ship now~({sx:.1f},{sy:.1f},{sz:.1f},{o:.3f}) row age {age:.1f}s step dt {dt:.1f}s", file=sys.stderr)
