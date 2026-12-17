#!/usr/bin/env python3
"""Every The Twin Fangs (3421) and Nek'zali (3470) death per pull: the raid (name suffix), the spell, the moment into the
fight, the killer: usage deaths.py <bots-events.sqlite> [--since-ms T] [--until-ms T] [--label L]."""
import sqlite3
import sys

NAMES = {1295115: "Clotted Bolt", 1308556: "Submerge", 1290338: "Caustic Globule (rupture)", 1303196: "Eternal Venom (overload)"}
args = sys.argv[2:]
since = int(args[args.index("--since-ms") + 1]) if "--since-ms" in args else 0
until = int(args[args.index("--until-ms") + 1]) if "--until-ms" in args else 1 << 62
label = args[args.index("--label") + 1] if "--label" in args else ""
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
encs = db.execute("select id, encounter_id, opened_ms, ended_ms from encounter where encounter_id in (3470,3421) and opened_ms between ? and ?"
                  " order by encounter_id, opened_ms", (since, until)).fetchall()
counts = {}
for eid, enc, opened, ended in encs:
    name = db.execute("select p.name from encounter_player p where p.encounter=? limit 1", (eid,)).fetchone()
    suffix = name[0][-2:] if name else "?"
    for guid, t, spell, killer in db.execute("select d.guid, d.t_ms, d.spell, d.killer_name from encounter_death d where d.encounter=?", (eid,)):
        who = db.execute("select name from encounter_player where encounter=? and guid=?", (eid, guid)).fetchone()
        sname = NAMES.get(spell, str(spell))
        print(f"{label}\t{enc}\t{eid}\t{suffix}\t{(t - opened) / 1000.0:.1f}\t{(ended - opened) / 1000.0:.1f}\t{who[0] if who else guid}\t{spell}\t{sname}\t{killer}")
        counts[(enc, sname)] = counts.get((enc, sname), 0) + 1
pulls = {}
for _, enc, _, _ in encs:
    pulls[enc] = pulls.get(enc, 0) + 1
for (enc, sname), n in sorted(counts.items()):
    print(f"# {label} {enc}: {sname} {n} over {pulls[enc]} pulls")
