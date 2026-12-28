"""One line per staged bot: its quest, accepted / turned in, and every credit the bot controller gave itself.

Usage: quest-table.py <bots-events.sqlite> <bots.json: name -> quest>"""
import json
import sqlite3
import sys
import time

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for name, quest in json.load(open(sys.argv[2])).items():
    rows = db.execute("SELECT t, feature, type, payload FROM event_row JOIN bot USING (guid) WHERE name = ? "
                      "AND subsystem = 'Guide' ORDER BY id", (name,)).fetchall()
    at = {}
    controller = []
    for t, feature, kind, payload in rows:
        p = json.loads(payload)
        if p.get("quest") != quest:
            continue
        clock = time.strftime("%H:%M:%S", time.localtime(t / 1000))
        if feature == "quest" and kind in ("accepted", "objectives_done", "turned_in", "problem"):
            at[kind] = clock + (f" ({p.get('reason')})" if kind == "problem" else f" npc {p['entry']}" if "entry" in p else "")
        if kind == "mechanic_skip" or (p.get("result") == "credited" and (
                p.get("kind") == "interacting" or p.get("use_did_not_credit") is not None or "objective_entry" in p)):
            controller.append(f"{clock} {kind} {payload}")
    print(quest, name, "PASS" if "turned_in" in at and not controller else "FAIL", at, "controller credits:", controller or "none")
