#!/usr/bin/env python3
"""Per Possession Barrage (1284103) cast in a Server.log: start (encounter time, instance, target), the end the
temporary TRACE1678 line records (cancel/finish, result, her victim at that moment, the cast's unit target),
and the echo lines with their target. With the watcher's output (taunt_watch.py), the taunt sent for each cast.
Usage: barrage_table.py <Server.log> [<watcher.out>]"""
import re, sys
rows, cur = [], None
for ln, line in enumerate(open(sys.argv[1], errors='replace'), 1):
    m = re.search(r'\[3470 t=([\d.]+)s i(\d+)\] .*casts 1284103 Possession Barrage on (\S+)', line)
    if m:
        cur = dict(line=ln, t=float(m.group(1)), inst=m.group(2), target=m.group(3), end='-', victim='-', echoes=[]); rows.append(cur); continue
    if cur is None: continue
    m = re.search(r'TRACE1678 (cancel|finish) spell 1284103 result (\d+) .* victim (\S+) target (\S+)', line)
    if m and cur['end'] in ('-',) or (m and m.group(1) == 'cancel'):
        if m: cur.update(end=f'{m.group(1)} {m.group(2)} @L{ln}', victim=m.group(3))
        continue
    m = re.search(r'\[3470 t=([\d.]+)s i(\d+)\] .*Possession Barrage echo (\d) at (\S+):', line)
    if m and m.group(2) == cur['inst']:
        cur['echoes'].append(f"{m.group(3)}@{m.group(4)}")
taunts = []
if len(sys.argv) > 2:
    taunts = [l for l in open(sys.argv[2]) if ' TAUNT ' in l]
print('| # | inst | start t (s) | Server.log line | cast target | end (result, line) | her victim at cast end | echoes |')
print('|---|---|---|---|---|---|---|---|')
for i, r in enumerate(rows, 1):
    print(f"| {i} | i{r['inst']} | {r['t']:.1f} | L{r['line']} | {r['target']} | {r['end']} | {r['victim']} | {len(r['echoes'])}: {' '.join(r['echoes'])} |")
