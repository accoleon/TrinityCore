#!/usr/bin/env python3
"""Survey (item 1353 area): the bots revived at the dungeon entrance and their walk back, from a bots-events.sqlite.

usage: survey-entrance-walk.py <bots-events.sqlite>

Per `Combat.death.revived how=dungeon_entrance` line (its x/y is where the bot lay dead; the revive puts it at the entrance):
the bot, its first damage line after the revive (seconds, target, where), and its first damage line on a boss of The Tomb
of Ula'tek (Zul'jan 257911, Hex Lord Malacrass 259854, Ula'tek 268956, Gore Rattle 259555) after the revive, if any.
Counts only; no fix.
"""
import math
import sqlite3
import sys


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    db = sqlite3.connect(f"file:{argv[1]}?mode=ro", uri=True)
    rows = db.execute("SELECT e.guid, b.name, e.t, e.x, e.y FROM event e LEFT JOIN bot b USING(guid) WHERE e.subsystem='Combat'"
                      " AND e.feature='death' AND e.type='revived' AND json_extract(e.payload,'$.how')='dungeon_entrance' ORDER BY e.t").fetchall()
    deaths = db.execute("SELECT count(*) FROM event WHERE subsystem='Combat' AND feature='death' AND type='died'").fetchone()[0]
    print(f"deaths {deaths}, revived at the dungeon entrance {len(rows)}")
    for guid, name, t, x, y in rows:
        first = db.execute("SELECT t, x, y, json_extract(payload,'$.target') FROM event WHERE guid=? AND t>? AND subsystem='Combat'"
                           " AND feature='damage' AND type='done' ORDER BY t LIMIT 1", (guid, t)).fetchone()
        boss = db.execute("SELECT t, json_extract(payload,'$.target') FROM event WHERE guid=? AND t>? AND subsystem='Combat'"
                          " AND feature='damage' AND type='done' AND json_extract(payload,'$.target_entry') IN (257911,259854,268956,259555)"
                          " ORDER BY t LIMIT 1", (guid, t)).fetchone()
        line = f"  {name}: died at ({x:.0f}, {y:.0f}), revived at the entrance"
        if first:
            line += f"; first damage {(first[0] - t) / 1000:.0f} s later on {first[3]} at ({first[1]:.0f}, {first[2]:.0f})"
        line += f"; on a boss {(boss[0] - t) / 1000:.0f} s later ({boss[1]})" if boss else "; no boss damage after the revive"
        print(line)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
