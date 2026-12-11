"""Per Nek'zali pull: melee and tank time on the ledges (z above 527 while Nek'zali's floor is 522), the longest span each
melee bot or tank stood over 20 yd from Nek'zali outside the Echo of Jawae phase, melee active time per spec, Nek'zali's
distance from the Soulcoil Well centre, result and kill time.
args: events.sqlite [encounter row id ...] (all Nek'zali rows when none)"""
import json, sqlite3, statistics, sys

LEDGE_Z = 527.0
LEDGE_TOP_Z = 528.5
SPEC = {70: 'Retribution', 71: 'Arms', 72: 'Fury', 73: 'Protection', 104: 'Guardian', 251: 'Frost DK', 66: 'Prot Paladin', 250: 'Blood DK', 581: 'Vengeance'}
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
ids = [int(a) for a in sys.argv[2:]] or [r[0] for r in db.execute("select id from encounter where encounter_id=3470 order by id")]
for eid in ids:
    t0, t1, result = db.execute("select opened_ms, ended_ms, result from encounter where id=?", (eid,)).fetchone()
    players = {g: (n, sp, role) for g, n, sp, role in db.execute("select guid, name, spec, role from encounter_player where encounter=?", (eid,))}
    melee = {g for g, p in db.execute("select guid, payload from event where feature='encounter' and type='stand_sample' and t between ? and ?", (t0, t1))
             if json.loads(p).get('role') in ('melee', 'tank')}
    # The Echo phase: from the first to the last damage on an Echo of Jawae (melee leave Nek'zali for the Echoes then).
    echo = db.execute("select min(t), max(t) from event where feature='damage' and type='done' and json_extract(payload,'$.target_entry')=263050 and t between ? and ?", (t0, t1)).fetchone()
    print(f"== encounter {eid} {result} {(t1 - t0) / 1000:.1f} s" + (f"; Echo phase {(echo[0] - t0) / 1000:.0f}-{(echo[1] - t0) / 1000:.0f} s" if echo[0] else ""))
    rows = []
    for g in sorted(melee, key=lambda g: players.get(g, (str(g),))[0]):
        name = players.get(g, (str(g), 0, ''))[0]
        evs = db.execute("select t, z from event where guid=? and z is not null and t between ? and ? order by t", (g, t0, t1)).fetchall()
        # A Possession Barrage walk-out (walk_out .. walk_out_end) is the mechanic's own 30 yd walk, not a chase.
        wo = []; open_t = None
        for t, ty in db.execute("select t, type from event where guid=? and feature='encounter' and type in ('walk_out','walk_out_end') and t between ? and ? order by t", (g, t0, t1)):
            if ty == 'walk_out' and open_t is None:
                open_t = t
            elif ty == 'walk_out_end' and open_t is not None:
                wo.append((open_t, t + 2000)); open_t = None
        if open_t is not None:
            wo.append((open_t, open_t + 12000))
        def above(limit):
            on = 0.0; stint = 0.0; longest = 0.0; prev = None
            for t, z in evs:
                if prev is not None:
                    dt = min((t - prev[0]) / 1000, 2.0)
                    if prev[1] > limit and not any(a <= prev[0] <= b for a, b in wo):
                        on += dt; stint += dt; longest = max(longest, stint)
                    else:
                        stint = 0.0
                prev = (t, z)
            return on, longest
        on, longest = above(LEDGE_Z)
        # The ledge's own surface is z 530 (the slope at an Echo of Jawae's north side reaches z 527-528).
        on_ledge, longest_ledge = above(LEDGE_TOP_Z)
        samples = db.execute("select t, z, payload from event where guid=? and feature='encounter' and type='stand_sample' and t between ? and ? order by t", (g, t0, t1)).fetchall()
        high = sum(1 for _, z, _ in samples if z is not None and z > LEDGE_Z)
        away = 0; run = 0; last_t = None
        for t, z, p in samples:
            d = json.loads(p)
            in_echo = echo[0] and echo[0] - 5000 <= t <= echo[1] + 5000
            if d.get('boss_yd', 0) > 20 and not in_echo:
                run = run + (t - last_t if last_t and run else 5000)
                away = max(away, run)
            else:
                run = 0
            last_t = t
        rows.append((name, high, on, longest, away / 1000, on_ledge, longest_ledge))
        print(f"  {name:14s} samples above z {LEDGE_Z:.0f}: {high:3d}  seconds above (walk-outs excluded): {on:5.1f}  longest stint: {longest:5.1f} s  above z {LEDGE_TOP_Z}: {on_ledge:5.1f} s (stint {longest_ledge:5.1f})  longest >20 yd from Nek'zali outside the Echo phase: {away / 1000:5.1f} s")
    act = {}
    for g, (n, sp, role) in players.items():
        if sp in SPEC:
            a, p = db.execute("select active_ms, present_ms from encounter_player where encounter=? and guid=?", (eid, g)).fetchone()
            if p:
                act.setdefault(SPEC[sp], []).append(100.0 * a / p)
    print("  active % per spec: " + ", ".join(f"{k} {statistics.mean(v):.1f} ({' '.join(f'{x:.0f}' for x in v)})" for k, v in sorted(act.items())))
    well = [json.loads(p).get('boss_no_go_yd') for p, in db.execute("select payload from event where feature='encounter' and type='stand_sample' and t between ? and ?", (t0, t1))]
    well = [w for w in well if w is not None]
    if well:
        print(f"  Nek'zali from the well centre (stand samples): median {statistics.median(well):.1f} max {max(well):.1f} yd")
    s2 = db.execute("select min(t_ms) from encounter_note where encounter=? and key='stage' and text like '%-> Stage Two%'", (eid,)).fetchone()[0]
    if s2 is not None:
        w2 = [json.loads(p).get('boss_no_go_yd') for p, in db.execute("select payload from event where feature='encounter' and type='stand_sample' and t between ? and ?", (t0 + s2, t1))]
        w2 = [w for w in w2 if w is not None]
        if w2:
            print(f"  Stage Two from {s2 / 1000:.0f} s: Nek'zali from the well centre median {statistics.median(w2):.1f} max {max(w2):.1f} yd")
    print(f"  worst melee/tank: most seconds above z {LEDGE_Z:.0f} {max(r[2] for r in rows):.1f}, longest stint {max(r[3] for r in rows):.1f} s; above z {LEDGE_TOP_Z}: most {max(r[5] for r in rows):.1f} s, longest stint {max(r[6] for r in rows):.1f} s")
