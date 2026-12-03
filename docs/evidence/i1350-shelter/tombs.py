#!/usr/bin/env python3
"""Glacial Tomb account of a Den of Nalorakk run: each tomb 246591, its member, and the time from encasement to its death.

The tomb and its member come from the script's `Glacial Tomb <guid> summoned on <member>` and `destroyed by` lines
(Server.log); the times from the bots-events rows: the encasement is the member's first Glacial Tomb 1241464 hit
within 60 s before the tomb's killing blow (Combat.damage.taken), the death the killing blow on the tomb
(Combat.damage.done killed=true).
Usage: tombs.py Server.log bots-events.sqlite [min_t_ms]
"""
import re
import sqlite3
import sys

summoned = re.compile(r"Glacial Tomb (\S+) summoned on (\S+) ")
destroyed = re.compile(r"Glacial Tomb (\S+) destroyed by (\S+), (\S+) freed")
tombs = {}
killers = {}
for line in open(sys.argv[1], errors="replace"):
    if m := summoned.search(line):
        tombs[m[1]] = m[2]
    elif m := destroyed.search(line):
        killers[m[1]] = m[2]

db = sqlite3.connect(f"file:{sys.argv[2]}?mode=ro", uri=True)
min_t = int(sys.argv[3]) if len(sys.argv) > 3 else 0
guid_of = dict((n, g) for g, n in db.execute("SELECT guid, name FROM bot"))
freed = []
for tomb, member in tombs.items():
    kill = db.execute("SELECT min(t) FROM event WHERE subsystem='Combat' AND feature='damage' AND type='done' AND t>=? "
                      "AND json_extract(payload,'$.target_guid')=? AND json_extract(payload,'$.killed')=1", (min_t, tomb)).fetchone()[0]
    start = None
    if kill:
        start = db.execute("SELECT min(t) FROM event WHERE guid=? AND subsystem='Combat' AND feature='damage' AND type='taken' "
                           "AND t BETWEEN ? AND ? AND json_extract(payload,'$.spell')=1241464",
                           (guid_of.get(member), kill - 60000, kill)).fetchone()[0]
    secs = (kill - start) / 1000.0 if kill and start else None
    freed.append((start or 0, tomb, member, killers.get(tomb, "-"), kill, secs))

for start, tomb, member, killer, kill, secs in sorted(freed):
    print(f"{tomb} on {member}: encased {start or '-'} destroyed {kill or '-'} by {killer} -> "
          f"{'%.1f s' % secs if secs is not None else 'n/a'}")
done = [f[5] for f in freed if f[5] is not None]
print(f"tombs {len(tombs)}, destroyed lines {len(killers)}, timed {len(done)}"
      + (f", median {sorted(done)[len(done) // 2]:.1f} s, worst {max(done):.1f} s" if done else ""))
