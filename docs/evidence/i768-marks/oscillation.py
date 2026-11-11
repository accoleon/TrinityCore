#!/usr/bin/env python3
"""Per-bot assist-target oscillation in a timestamped Bots.log (Appender flag 1).

Reads `YYYY-MM-DD_HH:MM:SS INFO Bot 'X' assists 'Y': attacking 'T' (entry N)` lines, keeps each bot's
target sequence (name + entry: the lines carry no GUID), and prints every run where one bot switches
between the same two targets more than twice (A -> B -> A -> B) within WINDOW seconds.
A switch away from a target that has a `killed '<name>' (entry N)` line since the bot picked it is a
kill, not a flip: several units share a name, so it ends the chain (`--names-only` keeps it in).
Usage: oscillation.py Bots.log [window_s] [--names-only]
"""
import re, sys
from datetime import datetime

LINE = re.compile(r"^(\S+) INFO Bot '([^']+)' assists '[^']+': attacking '([^']+)' \(entry (\d+)\)")
KILL = re.compile(r"^(\S+) INFO Bot '[^']+' killed '([^']+)' \(entry (\d+)\)")
args = [a for a in sys.argv[1:] if not a.startswith("--")]
names_only = "--names-only" in sys.argv
path, window = args[0], float(args[1]) if len(args) > 1 else 10.0
stamp = lambda s: datetime.strptime(s, "%Y-%m-%d_%H:%M:%S").timestamp()
switches = {}  # bot -> [(t, from, to, stamp, kill_driven)]
last = {}      # bot -> (target, picked_at)
killed = {}    # target -> last kill time
for raw in open(path, errors="replace"):
    k = KILL.match(raw)
    if k:
        killed[f"{k[2]}({k[3]})"] = stamp(k[1])
        continue
    m = LINE.match(raw)
    if not m:
        continue
    t = stamp(m[1])
    bot, target = m[2], f"{m[3]}({m[4]})"
    prev = last.get(bot)
    if prev and prev[0] != target:
        kill_driven = not names_only and killed.get(prev[0], -1) >= prev[1]
        switches.setdefault(bot, []).append((t, prev[0], target, m[1], kill_driven))
    if not prev or prev[0] != target:
        last[bot] = (target, t)
found = 0
for bot, sw in switches.items():
    for i in range(len(sw)):
        pair = frozenset((sw[i][1], sw[i][2]))
        run = [s for s in sw[i:] if s[0] - sw[i][0] <= window]
        chain = []
        for s in run:
            if frozenset((s[1], s[2])) != pair or s[4]:
                break
            chain.append(s)
        if len(chain) > 2:
            found += 1
            print(f"{bot}: {len(chain)} switches {' / '.join(sorted(pair))} from {chain[0][3]} to {chain[-1][3]}")
print(f"oscillations (>2 switches between the same two targets within {window:g} s): {found}")
print("switches per bot: " + ", ".join(f"{b} {len(s)}" for b, s in sorted(switches.items())))
