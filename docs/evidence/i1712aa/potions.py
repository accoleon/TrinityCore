#!/usr/bin/env python3
"""Per pull: each damage potion use (Items.consumable.used, category damage_potion) as seconds after the encounter opened,
and the aura uptime from encounter_aura. usage: potions.py SQLITE [ENCOUNTER_ID ...]"""
import json, sqlite3, sys

db = sqlite3.connect("file:%s?mode=ro" % sys.argv[1], uri=True)
want = [int(x) for x in sys.argv[2:]]
encs = db.execute("SELECT id, name, opened_ms, ended_ms, result FROM encounter ORDER BY id").fetchall()
for eid, name, opened, ended, result in encs:
    if want and eid not in want:
        continue
    guids = [g for (g,) in db.execute("SELECT guid FROM encounter_player WHERE encounter=?", (eid,))]
    if not guids:
        continue
    q = ("SELECT e.t, b.name, e.payload FROM event e JOIN bot b ON b.guid=e.guid WHERE e.feature='consumable' AND e.type='used' "
         "AND e.payload LIKE '%%damage_potion%%' AND e.guid IN (%s) AND e.t BETWEEN ? AND ? ORDER BY e.t" % ",".join("?" * len(guids)))
    rows = db.execute(q, guids + [opened - 60000, ended]).fetchall()
    aura = {r[0]: r[1:] for r in db.execute(
        "SELECT guid, spell, applications, uptime_ms FROM encounter_aura WHERE encounter=? AND spell IN (1236994,1236616)", (eid,))}
    names = dict(db.execute("SELECT guid, name FROM bot"))
    print("encounter %d %s %s %.1f s: %d potion uses" % (eid, name, result, (ended - opened) / 1000, len(rows)))
    for t, bot, payload in rows:
        p = json.loads(payload)
        print("  %-13s %-22s item %d  at %+.1f s" % (bot, p["name"], p["item"], (t - opened) / 1000))
    for g, (spell, apps, up) in sorted(aura.items(), key=lambda kv: names.get(kv[0], "")):
        print("  aura %-13s %d x%d uptime %.1f s" % (names.get(g, g), spell, apps, up / 1000))
