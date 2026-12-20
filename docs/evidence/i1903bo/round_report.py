#!/usr/bin/env python3
"""One i1903bo round from the slice's telemetry, first pull to the end of The Hoardmonger per instance: the casters' distance
to the nearest member at each begun Healing Breeze / Earth Bolt (`enemy_cast_begin` nearest_yd; retail +2..+5 medians
3.1 / 4.2 yd, ref-caster-reach.txt), the interrupts per member role (`interrupt_outcome` interrupted, trash only: before the
Hoardmonger's pull), the guard orders and guard caster rows, and the facing refusals (UNIT_NOT_INFRONT) per spell.
Usage: round_report.py DB RUN_ID INSTANCE:KEY[,INSTANCE:KEY...]"""
import json
import sqlite3
import statistics
import sys
from collections import Counter, defaultdict

dbp, run_id = sys.argv[1], int(sys.argv[2])
inst_key = {int(a): int(b) for a, b in (x.split(':') for x in sys.argv[3].split(','))}
db = sqlite3.connect(f"file:{dbp}?mode=ro", uri=True)
SPELLS = {1297696: 'Healing Breeze', 1241214: 'Earth Bolt'}
ROLE = {'Viadok': 'Brewmaster (tank)', 'Kukokarn': 'Restoration (healer)', 'Tuflashor': 'Feral', 'Tretrarreis': 'Arms', 'Saedragliax': 'Outlaw'}

win = {}
for inst in inst_key:
    first = db.execute("SELECT MIN(t) FROM event WHERE run_id = ? AND feature = 'pull' AND type = 'engaged' "
                       "AND json_extract(payload, '$.instance_id') = ?", (run_id, inst)).fetchone()[0]
    enc = db.execute("SELECT opened_ms, ended_ms, result FROM encounter WHERE run_id = ? AND instance_id = ? AND name = 'The Hoardmonger' "
                     "ORDER BY id DESC LIMIT 1", (run_id, inst)).fetchone()
    end = enc[1] if enc and enc[1] else db.execute("SELECT MAX(t) FROM event WHERE run_id = ?", (run_id,)).fetchone()[0]
    win[inst] = (first or 0, enc[0] if enc and enc[0] else end, end, enc[2] if enc else 'no pull')
print("instances (first pull .. Hoardmonger pull .. end):")
for inst, (a, p, b, r) in sorted(win.items()):
    print(f"  {inst} +{inst_key[inst]}: trash {(p - a) / 1000:.0f} s, Hoardmonger {r}")

near = defaultdict(list)
for t, p in db.execute("SELECT t, payload FROM event WHERE run_id = ? AND type = 'enemy_cast_begin'", (run_id,)):
    j = json.loads(p)
    inst = j.get('instance_id')
    if inst in win and win[inst][0] <= t <= win[inst][2] and j['spell'] in SPELLS and 'nearest_yd' in j:
        near[(inst_key[inst], j['spell'])].append(j['nearest_yd'])
print("\ncaster to the nearest member at begun casts (yd):")
for (key, sp), v in sorted(near.items()):
    print(f"  +{key} {SPELLS[sp]:<14} n {len(v):>3} median {statistics.median(v):5.1f}  > 10 yd {sum(x > 10 for x in v) / len(v):.2f}  > 25 yd {sum(x > 25 for x in v) / len(v):.2f}")

names = {g: n for g, n in db.execute("SELECT guid, name FROM bot")}
letter = {}
for (p,) in db.execute("SELECT payload FROM event WHERE run_id = ? AND type = 'engaged'", (run_id,)):
    j = json.loads(p)
    if j.get('victim') and j.get('instance_id') in win:
        letter.setdefault(j['victim'][-1], j['instance_id'])
kicks = Counter()
for t, g, p in db.execute("SELECT t, guid, payload FROM event WHERE run_id = ? AND type = 'interrupt_outcome'", (run_id,)):
    j = json.loads(p)
    n = names.get(g, '')
    inst = letter.get(n[-1:])
    if j.get('result') == 'interrupted' and inst in win and win[inst][0] <= t < win[inst][1]:
        kicks[ROLE.get(n[:-1], n[:-1])] += 1
tot = sum(kicks.values()) or 1
print("\ntrash interrupts per member (all copies; retail +24: Brewmaster 13, Outlaw 11, Arms 11, Feral 9, Restoration 3 = 0.06):")
for who, c in kicks.most_common():
    print(f"  {who:<22} {c:>4}  share {c / tot:.2f}")

guard = Counter()
for (p,) in db.execute("SELECT payload FROM event WHERE run_id = ? AND type = 'order' AND payload LIKE '%\"role\":\"guard\"%'", (run_id,)):
    guard[json.loads(p)['state']] += 1
rows = Counter(json.loads(p)['state'] for (p,) in db.execute("SELECT payload FROM event WHERE run_id = ? AND type = 'guard_caster'", (run_id,)))
print(f"\nguard orders by state: {dict(guard)}; guard_caster rows: {dict(rows)}")
ref = Counter()
for (p,) in db.execute("SELECT payload FROM event WHERE run_id = ? AND feature = 'facing' AND type = 'cast_refused'", (run_id,)):
    j = json.loads(p)
    if j['result'] == 'UNIT_NOT_INFRONT' and not j.get('cc'):
        ref[j['spell']] += 1
print(f"facing refusals UNIT_NOT_INFRONT (not crowd control), whole run, per spell: {dict(ref.most_common(8))}")
