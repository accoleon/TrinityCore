#!/usr/bin/env python3
"""Taunts of Nek'zali that fall inside each Possession Barrage cast (start .. start+6 s).
Cast starts: the watcher's START lines (wall clock, America/Los_Angeles, read within ~50 ms of the Server.log line).
Taunts: bots-events.sqlite - the staged `.bots cast` (Debug/test/cast) and the bots' own taunts
(Combat/encounter/tank_swap result taunted, boss Nek'zali).
Usage: taunt_offsets.py <bots-events.sqlite> <date YYYY-MM-DD> <watcher.out>..."""
import json, re, sqlite3, sys
from datetime import datetime
from zoneinfo import ZoneInfo
db, day, outs = sys.argv[1], sys.argv[2], sys.argv[3:]
tz = ZoneInfo('America/Los_Angeles')
starts = []
for o in outs:
    for l in open(o):
        m = re.match(r'(\d\d:\d\d:\d\d)\.(\d{3}) START #\d+ i(\d+) t=([\d.]+) on (\S+)', l)
        if m:
            ms = int(datetime.fromisoformat(f'{day}T{m.group(1)}').replace(tzinfo=tz).timestamp() * 1000) + int(m.group(2))
            starts.append((ms, m.group(3), float(m.group(4)), m.group(5)))
con = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
rows = con.execute("""select e.t, b.name, e.type, e.payload from event e join bot b on b.guid=e.guid
  where (e.subsystem='Debug' and e.feature='test' and e.type='cast') or (e.subsystem='Combat' and e.feature='encounter' and e.type='tank_swap')
  order by e.t""").fetchall()
taunts = []
for t, name, typ, payload in rows:
    p = json.loads(payload)
    if typ == 'cast' and p.get('spell') in (355, 6795) and 'Nek' in p.get('target', ''):
        taunts.append((t, name, p['spell'], 'staged', p.get('result')))
    elif typ == 'tank_swap' and p.get('result') == 'taunted' and 'Nek' in p.get('boss', ''):
        taunts.append((t, name, p.get('taunt'), 'bot tank_swap', p.get('cast_result')))
print('| cast start (wall) | inst | t (s) | cast target | taunts inside the 6 s cast: offset s, taunter, spell, source, result |')
print('|---|---|---|---|---|')
for ms, inst, t, target in starts:
    inside = [f'{(tt-ms)/1000:+.2f} {n} {s} {src} r{r}' for tt, n, s, src, r in taunts if ms <= tt <= ms + 6000]
    print(f"| {datetime.fromtimestamp(ms/1000, tz).strftime('%H:%M:%S.%f')[:-3]} | i{inst} | {t:.1f} | {target} | {'; '.join(inside) or 'none'} |")
