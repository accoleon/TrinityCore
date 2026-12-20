#!/usr/bin/env python3
"""Per creature cast, from each keystone run's first pull to the end of The Hoardmonger's pull: casts that went off (the
`timeline enemy_cast` rows: a creature's cast-bar cast that finished), kicked (the bots' `interrupt_outcome` interrupted),
stopped (a `stop_cast` of a stop order that covered the cast); begun = the `enemy_cast_begin` rows (a dungeon creature's cast-bar
cast that started); cut otherwise = begun - went off - kicked - stopped (the caster died or was held mid-cast). The shares
match the retail reader `ref_kicks.py`: kicked / begun, (kicked + stopped) / begun, not went off = (begun - went off) / begun. Per key level: the instances are grouped by the key given for each; a bot's instance is the one its
party's stop orders name (the staged copies differ by the name's last letter).
Usage: slice_kicks.py DB RUN_ID INSTANCE:KEY[,INSTANCE:KEY...]"""
import json
import sqlite3
import sys
from collections import defaultdict

dbp, run_id = sys.argv[1], int(sys.argv[2])
inst_key = {int(a): int(b) for a, b in (x.split(':') for x in sys.argv[3].split(','))}
db = sqlite3.connect(f"file:{dbp}?mode=ro", uri=True)

windows = {}
for inst in inst_key:
    enc = db.execute("SELECT ended_ms, result FROM encounter WHERE run_id = ? AND instance_id = ? AND name = 'The Hoardmonger' "
                     "ORDER BY id DESC LIMIT 1", (run_id, inst)).fetchone()
    first = db.execute("SELECT MIN(t) FROM event WHERE run_id = ? AND feature = 'pull' AND type = 'engaged' "
                       "AND json_extract(payload, '$.instance_id') = ?", (run_id, inst)).fetchone()[0]
    end = enc[0] if enc and enc[0] else db.execute("SELECT MAX(t) FROM event WHERE run_id = ?", (run_id,)).fetchone()[0]
    windows[inst] = (first or 0, end, enc[1] if enc else 'no kill yet')

# The instance a bot fights in: the copy letter (the name's last letter) of the bots whose stop orders name an instance.
names = {g: n for g, n in db.execute("SELECT guid, name FROM bot")}
letter_inst = {}
for (p,) in db.execute("SELECT payload FROM event WHERE run_id = ? AND type = 'stop_order'", (run_id,)):
    j = json.loads(p)
    letter_inst.setdefault(j['bot'][-1], j['instance_id'])
bot_inst = {g: letter_inst.get(n[-1]) for g, n in names.items() if n}

began = defaultdict(int)
for t, p in db.execute("SELECT t, payload FROM event WHERE run_id = ? AND type = 'enemy_cast_begin'", (run_id,)):
    j = json.loads(p)
    inst = j.get('instance_id')
    if inst not in windows or not (windows[inst][0] <= t <= windows[inst][1]):
        continue
    began[(inst_key[inst], j['caster_entry'], j['spell'])] += 1
begun = defaultdict(int)
kicked = defaultdict(int)
stopped = defaultdict(int)
spell_name = {}
for t, p in db.execute("SELECT t, payload FROM event WHERE run_id = ? AND type = 'enemy_cast'", (run_id,)):
    j = json.loads(p)
    inst = j.get('instance_id')
    if inst not in windows or not (windows[inst][0] <= t <= windows[inst][1]):
        continue
    begun[(inst_key[inst], j['caster_entry'], j['spell'])] += 1
for t, guid, p in db.execute("SELECT t, guid, payload FROM event WHERE run_id = ? AND type = 'interrupt_outcome'", (run_id,)):
    j = json.loads(p)
    inst = bot_inst.get(guid)
    if j.get('result') != 'interrupted' or inst not in windows or not (windows[inst][0] <= t <= windows[inst][1]):
        continue
    kicked[(inst_key[inst], j['victim_entry'], j['spell'])] += 1
last_order = {}
for t, typ, guid, p in db.execute("SELECT t, type, guid, payload FROM event WHERE run_id = ? AND type IN ('stop_order', 'stop_cast') ORDER BY id", (run_id,)):
    j = json.loads(p)
    if typ == 'stop_order':
        last_order[j['bot']] = (j, j['instance_id'])
        continue
    name = names.get(guid)
    if name not in last_order:
        continue
    order, inst = last_order.pop(name)
    if inst not in windows or not (windows[inst][0] <= t <= windows[inst][1]):
        continue
    for c in order['casts'].split(','):
        entry, spell = (int(x) for x in c.split(':'))
        stopped[(inst_key[inst], entry, spell)] += 1

print("instance windows (first pull .. Hoardmonger end):")
for inst, (a, b, r) in sorted(windows.items()):
    print(f"  instance {inst} +{inst_key[inst]}: {(b - a) / 1000:.0f} s, Hoardmonger {r}")
print()
print(f"{'key':>3} {'caster':>7} {'spell':>8} {'begun':>6} {'went off':>8} {'kicked':>6} {'stopped':>7} {'cut':>4} {'kicked/begun':>12} {'(k+s)/begun':>11} {'not went off':>12}")
for k in sorted(set(began) | set(begun) | set(kicked) | set(stopped)):
    off, ki, st = begun[k], kicked[k], stopped[k]
    b = max(began[k], off + ki + st)
    if b < 2:
        continue
    print(f"{k[0]:>3} {k[1]:>7} {k[2]:>8} {b:>6} {off:>8} {ki:>6} {st:>7} {b - off - ki - st:>4} {ki / b:>12.2f} {(ki + st) / b:>11.2f} {(b - off) / b:>12.2f}")
