#!/usr/bin/env python3
"""Every Glacial Tomb 1241464 application on a party member, from the bot events DB and the Server.log script lines.

An application is a run of 1241464 periodic ticks (kind periodic; a missed hit has none) (every 2 s) on one member with no gap over 3 s; it starts one tick
before its first tick and ends at its last tick. How it ended: the member's tomb died (Server.log `destroyed by ...,
<member> freed` names the tomb; the events DB gives the kill time), the member died, the aura script removed it with
no living tomb, or it is still on at the end of the window. `after_fight_s` is the end minus the last kill of a
non-tomb creature by the party before the end (0 when the application ended before that kill).

usage: tomb-apps.py EVENTS.sqlite SERVER.log [MIN_T_MS]   (events before MIN_T_MS are left out)
"""
import json
import re
import sqlite3
import sys

TOMB_AURA = 1241464
TOMB_ENTRY = 246591


def main():
    db = sqlite3.connect(sys.argv[1])
    log = open(sys.argv[2], errors="replace").read().splitlines()

    # Creature guids are counted per instance, so a tomb is keyed by (party letter, guid).
    tomb_of = {}      # (party, tomb guid) -> member summoned on
    freed_by = {}     # (party, tomb guid) -> killer
    no_tomb = {}      # member -> count of removals with no living tomb
    summon_lines = []
    for line in log:
        m = re.search(r"Glacial Tomb (Creature-\S+) summoned on (\S+)", line)
        if m:
            tomb_of[(m.group(2)[1:2], m.group(1))] = m.group(2)
        m = re.search(r"Glacial Tomb (Creature-\S+) destroyed by (.+?), (\S+) freed", line)
        if m:
            freed_by[(m.group(3)[1:2], m.group(1))] = m.group(2)
            tomb_of.setdefault((m.group(3)[1:2], m.group(1)), m.group(3))
        m = re.search(r"Glacial Tomb 1241464 on (\S+) has no living tomb", line)
        if m:
            no_tomb[m.group(1)] = no_tomb.get(m.group(1), 0) + 1
        if "Glacial Tomb summon 1241468" in line:
            summon_lines.append(line)

    min_t = int(sys.argv[3]) if len(sys.argv) > 3 else 0
    names = dict(db.execute("SELECT guid, name FROM bot"))
    ticks = {}
    for guid, t in db.execute(
            "SELECT guid, t FROM event WHERE subsystem='Combat' AND feature='damage' AND type='taken' "
            "AND json_extract(payload,'$.spell')=? AND json_extract(payload,'$.kind')='periodic' AND t >= ? ORDER BY t", (TOMB_AURA, min_t)):
        ticks.setdefault(names.get(guid, str(guid)), []).append(t)

    tomb_kill = {}    # (party, tomb guid) -> kill time
    nontomb_kills = {}  # party letter -> [t]
    for guid, t, payload in db.execute(
            "SELECT guid, t, payload FROM event WHERE subsystem='Combat' AND feature='damage' AND type='done' "
            "AND json_extract(payload,'$.killed')=1 AND t >= ?", (min_t,)):
        p = json.loads(payload)
        if p.get("target_entry") == TOMB_ENTRY:
            tomb_kill.setdefault((names.get(guid, "?")[1:2], p.get("target_guid")), t)
        else:
            nontomb_kills.setdefault(names.get(guid, "?")[1:2], []).append(t)

    deaths = {}
    for guid, t in db.execute(
            "SELECT guid, t FROM event WHERE (feature='death' OR type='death' OR type='died') AND t >= ? ORDER BY t", (min_t,)):
        deaths.setdefault(names.get(guid, str(guid)), []).append(t)

    last_t = db.execute("SELECT max(t) FROM event").fetchone()[0]
    tombs_by_member = {}
    for tomb, member in tomb_of.items():
        tombs_by_member.setdefault(member, []).append(tomb)

    print("party member start_ms end_ms dur_s ticks how after_fight_s")
    worst = 0.0
    for member in sorted(ticks):
        ts = ticks[member]
        runs, cur = [], [ts[0]]
        for t in ts[1:]:
            if t - cur[-1] > 3000:
                runs.append(cur)
                cur = [t]
            else:
                cur.append(t)
        runs.append(cur)
        for run in runs:
            start, end = run[0] - 2000, run[-1]
            how = "open at window end" if last_t - end < 3000 else "aura removed (no living tomb / other)"
            for tomb in tombs_by_member.get(member, []):
                k = tomb_kill.get(tomb)
                if k is not None and end - 500 <= k <= end + 2500:
                    how = f"tomb {tomb[1][-4:]} died ({freed_by.get(tomb, 'killer unknown')})"
                    break
            else:
                for d in deaths.get(member, []):
                    if end - 500 <= d <= end + 2500:
                        how = "member died"
                        break
            kills = [k for k in nontomb_kills.get(member[1:2], []) if k <= end]
            after = max(0.0, (end - max(kills)) / 1000.0) if kills and max(kills) >= start else 0.0
            worst = max(worst, after)
            print(f"{member[1:2]} {member} {start} {end} {(end - start) / 1000:.1f} {len(run)} {how!r} {after:.1f}")
    print(f"worst after_fight_s {worst:.1f}")
    print("removals with no living tomb per member:", no_tomb)
    print("summon lines:", len(summon_lines))
    for line in summon_lines:
        if "tomb none" in line:
            print("  NO TOMB:", line)


if __name__ == "__main__":
    main()
