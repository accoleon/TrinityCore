#!/usr/bin/env python3
"""Pair each Hoardmonger boss_event timeline entry (event 2 Bellow, event 3 Slam) with the next
`The Hoardmonger casts ...` Server.log line of that event, and say whether the predicted spell is the cast one.

usage: hoard_pairs.py <bots-events.sqlite> <Server.log> <since UTC 'YYYY-MM-DD HH:MM:SS'>

Server.log lines carry the appender timestamp (`Appender.Server` flag 1, UTC, 1 s resolution). One row per
occurrence: consecutive `added` entries of one event before the same cast line are one prediction (the latest is shown,
a changed spell among them is printed). `after_change` marks the first cast of an alternative that differs from the
event's previous cast (Resourceful Measures switched it): the predictor can only know it after that cast.
"""
import re
import sqlite3
import sys
from datetime import datetime, timezone

EVENT_OF = {1234681: 2, 1235125: 2, 1234021: 3, 1235129: 3}

db, log, since = sys.argv[1], sys.argv[2], sys.argv[3]
since_ms = int(datetime.strptime(since, "%Y-%m-%d %H:%M:%S").replace(tzinfo=timezone.utc).timestamp() * 1000)

casts = []  # (epoch s, event, spell, line no)
pat = re.compile(r"^(\d{4}-\d\d-\d\d_\d\d:\d\d:\d\d) .*The Hoardmonger casts .*\((\d+)\)")
with open(log, errors="replace") as f:
    for n, line in enumerate(f, 1):
        m = pat.search(line)
        if not m:
            continue
        spell = int(m.group(2))
        if spell not in EVENT_OF:
            continue
        t = datetime.strptime(m.group(1), "%Y-%m-%d_%H:%M:%S").replace(tzinfo=timezone.utc).timestamp()
        casts.append((t, EVENT_OF[spell], spell, n))

con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
rows = con.execute(
    "SELECT id, t, json_extract(payload,'$.event'), json_extract(payload,'$.spell') FROM event "
    "WHERE subsystem='Combat' AND feature='timeline' AND type='entry' AND json_extract(payload,'$.state')='added' "
    "AND json_extract(payload,'$.source')='boss_event' AND json_extract(payload,'$.caster_entry')=241812 AND t >= ? "
    "ORDER BY id", (since_ms,)).fetchall()

occ = {}  # (event, cast line) -> [first entry, spells seen]
order = []
for eid, t, event, spell in rows:
    nxt = next((c for c in casts if c[1] == event and c[0] >= int(t / 1000)), None)
    key = (event, nxt[3] if nxt else None)
    if key not in occ:
        occ[key] = [(eid, t, spell), {spell}, nxt]
        order.append(key)
    else:
        occ[key][0] = (eid, t, spell)   # the latest prediction before the cast
        occ[key][1].add(spell)

# A cast line is a cast when the timeline shows that spell's cast bar from the Hoardmonger within 3 s of the line
# (the script logs before DoCast; a DoCast while the previous cast still runs fails and has no cast bar).
bars = [(int(t / 1000), sp) for t, sp in con.execute(
    "SELECT t, json_extract(payload,'$.spell') FROM event WHERE subsystem='Combat' AND feature='timeline' AND type='entry' "
    "AND json_extract(payload,'$.state')='added' AND json_extract(payload,'$.source')='cast_bar' "
    "AND json_extract(payload,'$.caster_entry')=241812 AND t >= ?", (since_ms,))]
def cast_ok(c):
    return any(sp == c[2] and c[0] - 1 <= bt <= c[0] + 3 for bt, sp in bars)

LOWEST = {2: 1234681, 3: 1234021}
counts = {"match": 0, "after_change": 0, "mismatch": 0, "no_cast": 0}
rule_ok = []
print("entry_id | entry_utc | event | predicted | rule (last cast, else lowest) | cast (Server.log line) | cast_utc | cast bar | match | note")
for key in order:
    (eid, t, spell), spells, nxt = occ[key]
    ts = datetime.fromtimestamp(t / 1000, timezone.utc).strftime("%H:%M:%S.%f")[:-3]
    event = key[0]
    done = [c for c in casts if c[1] == event and c[0] < int(t / 1000) and cast_ok(c)]
    rule = done[-1][2] if done else LOWEST[event]
    rule_ok.append(spell == rule)
    if not nxt:
        counts["no_cast"] += 1
        print(f"{eid} | {ts} | {event} | {spell} | {rule} | - | - | - | - | no cast line after it")
        continue
    ct, _, cspell, line = nxt
    ok = spell == cspell
    note = []
    if len(spells) > 1:
        note.append(f"re-added as {sorted(spells)}")
    if ok:
        counts["match"] += 1
    elif cspell != rule:
        counts["after_change"] += 1
        note.append("first cast of an alternative the boss had not cast since its last change")
    else:
        counts["mismatch"] += 1
    cts = datetime.fromtimestamp(ct, timezone.utc).strftime("%H:%M:%S")
    print(f"{eid} | {ts} | {event} | {spell} | {rule} | {cspell} (line {line}) | {cts} | {'yes' if cast_ok(nxt) else 'NO (failed)'} | "
          f"{'yes' if ok else 'NO'} | {'; '.join(note)}")
print()
print("counts:", counts)
print(f"predicted == rule on {sum(rule_ok)} of {len(rule_ok)} rows")
