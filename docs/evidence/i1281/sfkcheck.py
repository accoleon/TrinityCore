#!/usr/bin/env python3
"""Item 1281: Shadowfang Keep floor-exit acceptance per party.

usage: sfkcheck.py <bots-events.sqlite> <run_id> <tank_guid>[,<tank_guid>...]

Per tank (party): Movement.z.jump rows with dz <= -2 within 10 yd (2D) of (-151.6, 2177.3); Group.wedge.wedge rows
within 5 yd of (-146.6, 2177.8) whose measurement says wedged > 60 s; the step 14 done -> step 15 done transit (s);
every Travel.steer.floor_exit row and every floor_exit leg on map 33.
"""
import json, math, re, sqlite3, sys

db, run = sys.argv[1], int(sys.argv[2])
tanks = [int(g) for g in sys.argv[3].split(",")]
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
t0 = con.execute("SELECT started_ms FROM run WHERE run_id=?", (run,)).fetchone()[0]
print(f"# run_id {run} t0 {t0}")
fails = 0
for g in tanks:
    name = (con.execute("SELECT name FROM bot WHERE guid=?", (g,)).fetchone() or ["?"])[0]
    rows = con.execute("SELECT t, subsystem, feature, type, x, y, z, payload FROM event WHERE run_id=? AND guid=? AND map=33 "
                       "AND ((subsystem='Movement' AND feature='z' AND type='jump') OR (subsystem='Group' AND feature='wedge' AND type='wedge') "
                       "OR (subsystem='Guide' AND feature='step' AND type='done') OR (subsystem='Travel' AND feature='steer' AND type IN ('floor_exit','leg'))) "
                       "ORDER BY t", (run, g)).fetchall()
    jumps, wedges, exits, exit_legs = [], [], [], []
    done = {}
    party = "?"
    for t, sub, feat, typ, x, y, z, payload in rows:
        p = json.loads(payload)
        s = (t - t0) / 1000.0
        if typ == "jump" and p.get("dz", 0) <= -2 and math.hypot(x + 151.6, y - 2177.3) <= 10:
            jumps.append(f"+{s:.1f}s ({x:.1f},{y:.1f},{z:.1f}) dz {p['dz']:.2f}")
        elif typ == "wedge" and math.hypot(x + 146.6, y - 2177.8) <= 5:
            m = re.search(r"wedged (\d+) s", p.get("measurement", ""))
            if m and int(m.group(1)) > 60:
                wedges.append(f"+{s:.1f}s wedged {m.group(1)} s")
        elif typ == "done" and p.get("guide", "").endswith("Shadowfang Keep"):
            done.setdefault(p.get("step"), s)
            party = p.get("group") if party == "?" else party
        elif typ == "floor_exit":
            exits.append(f"+{s:.1f}s ({x:.1f},{y:.1f},{z:.1f}) result={p['result']} direct_type={p.get('direct_type')} "
                         f"end=({p['end_x']:.1f},{p['end_y']:.1f},{p['end_z']:.1f}) tries={p['tries']}")
        elif typ == "leg" and str(p.get("leg_cause", "")).startswith("floor_exit"):
            exit_legs.append(f"+{s:.1f}s {p['leg_cause']} leg_z {p['leg_z']:.1f}")
    transit = f"{done[15] - done[14]:.1f} s (step 14 done +{done[14]:.1f}, step 15 done +{done[15]:.1f})" if 14 in done and 15 in done \
        else f"incomplete (step 14 done {done.get(14)}, step 15 done {done.get(15)})"
    bad = bool(jumps or wedges)
    fails += bad
    print(f"{party} tank {name} ({g}): {'FAIL' if bad else 'PASS'} | drop jumps<=-2 near (-151.6,2177.3): {len(jumps)} | "
          f"wedged>60s at (-146.6,2177.8): {len(wedges)} | step14->15 transit {transit} | floor_exit rows {len(exits)} legs {len(exit_legs)}")
    for line in jumps + wedges + exits + exit_legs:
        print("    " + line)
print(f"# acceptance: {'pass' if not fails else 'fail'} ({fails} failing tank(s) of {len(tanks)})")
