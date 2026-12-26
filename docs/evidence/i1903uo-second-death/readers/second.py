#!/usr/bin/env python3
"""Every death of a set and how its member came back, the times to the next boss, and the bleeding members after a fight.
BACK: alive and within 30 yd of a living tank. WOKE: creatures whose fight began within 45 yd of the member on its way back while it stood over 45 yd from
the tank. Boss gate: suffix o. from Loa Speaker Nanea's first fight to Nalorakk's opening, suffix p. and the older set from the second gather's first
fight to The Hoardmonger's opening.
usage: second.py EVENTS.SQLITE [--old]   (--old: a set of whole keys, the two gates of every key alone)"""
import json, math, sqlite3, statistics, sys

BOSS, SECOND, CRITTERS = 244889, (1060, 16100), {254923}     # Snake is a critter (creature type 8)
db = sqlite3.connect("file:%s?mode=ro" % sys.argv[1], uri=True, timeout=30)
old = "--old" in sys.argv
run = db.execute("select max(run_id) from keystone_run").fetchone()[0]
gates = {"o": [], "p": []}
back_ok = staged = 0
for key, inst, start in db.execute("select id, instance_id, started_ms from keystone_run where run_id=? order by id", (run,)).fetchall():
    members = db.execute("select guid, name, role from keystone_member where keystone_run=?", (key,)).fetchall()
    who = {g: n for g, n, _ in members}
    tank = next(g for g, _, r in members if r == "tank")
    label, ids = members[0][1][-2:], ",".join(map(str, who))
    opened = {n: t for n, t in db.execute("select name, min(opened_ms) from encounter where run_id=? and instance_id=? group by name", (run, inst))}
    nanea = db.execute("select min(c.begin_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=?", (run, inst, BOSS)).fetchone()[0]
    second = db.execute("select min(t) from event_row where run_id=? and instance_id=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='begin' "
                        "and json_extract(payload,'$.chain') in (%s,%s)" % SECOND, (run, inst)).fetchone()[0] if old else \
        db.execute("select min(begin_ms) from creature_combat where run_id=? and instance_id=?", (run, inst)).fetchone()[0]
    line = []
    for kind, a, b in (("o", nanea, opened.get("Nalorakk")), ("p", second, opened.get("The Hoardmonger"))):
        if a and b and b > a and (old or label[0] == kind):
            gates[kind].append((b - a) / 1000)
            line.append("%s %.0f" % ("nanea_to_nalorakk_s" if kind == "o" else "gather_to_hoardmonger_s", (b - a) / 1000))
    print("==", label, " ".join(line) or "no gate")
    if old:
        continue
    track = {}
    for t, g, x, y, flags in db.execute("select t, guid, x/100.0, y/100.0, flags from member_sample where run_id=? and instance_id=? and t>=? order by t", (run, inst, start)):
        track.setdefault(g, []).append((t, x, y, flags))
    fights = db.execute("select c.begin_ms, c.begin_x, c.begin_y, u.name, u.entry from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=?", (run, inst)).fetchall()
    kills = db.execute("select t, guid from event_row where run_id=? and type='kill' and subsystem='Debug' and guid in (%s)" % ids, (run,)).fetchall()
    deaths = db.execute("select t, guid, payload from event_row where run_id=? and instance_id=? and feature='death' and type='died' and guid in (%s) order by t" % ids, (run, inst)).fetchall()
    lives = db.execute("select t, guid, payload from event_row where run_id=? and instance_id=? and feature='death' and type='revived' and guid in (%s) order by t" % ids, (run, inst)).fetchall()
    tank_at = lambda t: min(track[tank], key=lambda s: abs(s[0] - t))
    for t, g, payload in deaths:
        d = json.loads(payload)
        ours = any(k == g and abs(kt - t) < 600 for kt, k in kills)
        call = db.execute("select payload from event_row where run_id=? and guid=? and feature='recovery' and type='call' and t>=? order by t limit 1", (run, g, t)).fetchone()
        c = json.loads(call[0]) if call else {}
        stood = next(((lt, json.loads(p)) for lt, lg, p in lives if lg == g and lt >= t), None)
        after = next((dt for dt, dg, _ in deaths if dg == g and dt > t), 1 << 62)
        near = woke = None
        if stood:
            for s in track[g]:
                if s[0] < stood[0] or s[0] >= after or not s[3] & 1:
                    continue
                q = tank_at(s[0])
                if q[3] & 1 and math.dist(s[1:3], q[1:3]) <= 30:
                    near = s[0]
                    break
            stop = near or min(after, track[g][-1][0])
            woke = []
            for b, x, y, name, entry in fights:
                if stood[0] <= b <= stop and x is not None and entry not in CRITTERS:
                    m, q = min(track[g], key=lambda s: abs(s[0] - b)), tank_at(b)
                    if math.dist(m[1:3], (x, y)) <= 45 and math.dist(m[1:3], q[1:3]) > 45:
                        woke.append(name)
        staged += ours
        good = near is not None and not woke
        back_ok += ours and good
        q = tank_at(t)
        me = min(track[g], key=lambda s: abs(s[0] - t))
        print("  DEATH %6.1f %s %s killer=%s tank_yd=%.0f ready=%s charges=%s carrier=%s way_shut=%s | %s after %s s, back %s s, woke %s%s" % (
            (t - start) / 1000, who[g], "staged" if ours else "OWN", d.get("killer_name") or "-", math.dist(me[1:3], q[1:3]), c.get("battle_res_ready"), c.get("charges"),
            c.get("carrier") or "-", c.get("way_shut"), stood[1].get("how") if stood else "never", round((stood[0] - t) / 1000, 1) if stood else "-",
            round((near - t) / 1000, 1) if near else "-", ",".join(woke) if woke else 0,
            " DIED_WITHIN_5S" if stood and after - stood[0] < 5000 and not any(k == g and abs(kt - after) < 600 for kt, k in kills) else ""))
    # A periodic effect after the fight, below 80 percent; one case a member in 5 s.
    seen, bleeds = {}, []
    for t, g, hp, most in db.execute("select t, guid, hp, max_hp from damage_taken where run_id=? and instance_id=? and kind='periodic' and guid in (%s) and t>=? order by t" % ids, (run, inst, start)):
        state = max((e for e in track.get(tank, []) if e[0] <= t), default=None)
        mine = max((e for e in track.get(g, []) if e[0] <= t), default=None)
        if not hp or hp / most >= .8 or not state or state[3] & 4 or not mine or mine[3] & 4 or t - seen.get(g, 0) < 5000:
            continue
        seen[g] = t
        heal = db.execute("select min(t) from heal_done where run_id=? and target in (select id from unit where low=? and guid like 'Player%') and t>=? and effective>0", (run, g, t)).fetchone()[0]
        wait = None if heal is None else (heal - t) / 1000
        mounts = db.execute("select count(*) from member_sample where run_id=? and guid in (%s) and t between ? and ? and spell=130092" % ids, (run, t, heal or t + 5000)).fetchone()[0]
        print("  BLEED %.1f %s hp %.0f heal_after %s mount_cast_samples %d" % ((t - start) / 1000, who[g], 100 * hp / most, wait, mounts))
for kind, values in gates.items():
    if values:
        print("GATE %s n %d median %.0f min %.0f max %.0f" % (kind, len(values), statistics.median(values), min(values), max(values)))
if not old:
    print("STAGED deaths %d, back with the party without waking a creature %d" % (staged, back_ok))
