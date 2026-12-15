#!/usr/bin/env python3
"""Pool exit times from the slice's bot event file: for every GM placement into the Twin Fangs venom pool
(a Travel.teleport row whose destination z is the bed 444.8 or the surface 466.2), the first later event of that bot
standing on the platform (z >= 467.5), and the swim link rows (Travel.navlink.cross kind swim) between.
Usage: pool-exits.py EVENTS.sqlite [SINCE_MS]"""
import json, sqlite3, sys, datetime
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
rows = db.execute("SELECT e.id,e.t,b.name,e.payload FROM event e JOIN bot b ON b.guid=e.guid "
                  "WHERE e.subsystem='Travel' AND e.feature='teleport' AND e.type='teleported' ORDER BY e.id").fetchall()
out = []
for eid, t, name, payload in rows:
    p = json.loads(payload)
    tz = p.get('to_z', 0)
    if not (444 < tz < 445.5 or 466 < tz < 466.5) or (len(sys.argv) > 2 and t < int(sys.argv[2])):
        continue
    kind = 'bed' if tz < 450 else 'surface'
    # The rows right after the placement can still carry the position before the teleport: the exit is timed from the
    # bot's first row in the pool (z < 467) to its first row on the platform after that.
    arrive = db.execute("SELECT e.id FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name=? AND e.id>? AND e.z<467 AND e.t<=?+3000 "
                        "ORDER BY e.id LIMIT 1", (name, eid, t)).fetchone()
    nxt = db.execute("SELECT e.t,e.x,e.y,e.z FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name=? AND e.id>? AND e.z>=467.5 "
                     "ORDER BY e.id LIMIT 1", (name, arrive[0])).fetchone() if arrive else None
    swims = db.execute("SELECT e.t,json_extract(e.payload,'$.result'),json_extract(e.payload,'$.link') FROM event e JOIN bot b ON b.guid=e.guid "
                       "WHERE b.name=? AND e.id>? AND e.subsystem='Travel' AND e.feature='navlink' AND e.type='cross' "
                       "AND json_extract(e.payload,'$.kind')='swim' AND (? IS NULL OR e.t<=?) ORDER BY e.id",
                       (name, eid, nxt[0] if nxt else None, nxt[0] if nxt else None)).fetchall()
    first_swim = next(((s[0] - t) / 1000 for s in swims if s[1] == 'hop'), None)
    at = datetime.datetime.fromtimestamp(t / 1000).strftime('%H:%M:%S.%f')[:-3]
    out.append((at, name, kind, (p['to_x'], p['to_y'], tz), (nxt[0] - t) / 1000 if nxt else None,
                (round(nxt[1], 1), round(nxt[2], 1), round(nxt[3], 1)) if nxt else None, first_swim, ','.join(f"{s[2]}:{s[1]}" for s in swims)))
print(f"{'placed':12} {'bot':14} {'into':8} {'to':22} {'platform_s':>10} {'first platform event at':26} {'swim_hop_s':>10} swim rows")
for at, name, kind, to, dt, pos, fs, sw in out:
    print(f"{at:12} {name:14} {kind:8} {str(tuple(round(v,1) for v in to)):22} {('%.1f' % dt) if dt is not None else 'never':>10} {str(pos):26} {('%.1f' % fs) if fs is not None else '-':>10} {sw}")
for kind in ('bed', 'surface'):
    ts = sorted(r[4] for r in out if r[2] == kind and r[4] is not None)
    n = sum(1 for r in out if r[2] == kind)
    if ts:
        print(f"{kind}: {len(ts)}/{n} reached the platform, median {ts[len(ts)//2]:.1f} s, worst {ts[-1]:.1f} s")
