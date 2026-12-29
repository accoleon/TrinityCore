"""Objectives and turn-ins per quest and bot from a slice's bots-events.sqlite: `python3 turn-ins.py <db>`."""
import collections
import json
import sqlite3
import sys

QUESTS = (91566, 94844, 94845, 94848, 94849, 94855, 91583, 91597, 91598, 91599, 91600, 91603, 91605, 91606,
          86545, 90875, 91533, 91546, 92510)
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
names = dict(db.execute("SELECT guid, name FROM bot"))
builds = {r: b for r, b in db.execute("SELECT run_id, build FROM run")}
turned = collections.defaultdict(list)
objectives = collections.defaultdict(set)
faked = collections.Counter()
for run, guid, kind, payload in db.execute(
        "SELECT run_id, guid, type, payload FROM event_row WHERE feature IN ('quest', 'interact') ORDER BY id"):
    row = json.loads(payload)
    quest = row.get("quest")
    if quest not in QUESTS:
        continue
    if kind == "objective":
        objectives[quest, run, names.get(guid)].add(row["objective"])
    elif kind == "turned_in":
        turned[quest].append((run, names.get(guid)))
    elif kind == "mechanic_skip" or (row.get("kind") == "spawnless_objective" and "objective_entry" in row):
        faked[quest, run, names.get(guid), kind, row.get("objective_entry")] += 1
for quest in QUESTS:
    print(quest, "turned in:", "; ".join(
        f"{bot} (run {run}, {builds[run][:12]}, objectives {sorted(objectives[quest, run, bot])})" for run, bot in turned[quest]))
print("credits the bot gave itself (mechanic_skip or by entry):", dict(faked) or "none")
