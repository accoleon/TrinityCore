#!/usr/bin/env python3
"""Ours beside retail, per creature and ability, from the keystone run's first pull to the end of The Hoardmonger's pull.
Ours (the slice's telemetry database): creature-minutes alive (first to last damage event of each creature), casts (the
`timeline enemy_cast` rows for spells with a cast bar; an instant spell is counted as its damage events from one caster
within 300 ms, marked ~), landed hits on players, damage (damage + absorbed - staggered: the Warcraft Logs absorbed leaves the
Brewmaster's stagger out). Retail: ref_trash.py --json. Ratios ours/retail; retail casts per minute pooled over every run of REF_JSON, retail damage per hit at KEY.
Damage per hit is over the non-tank players' hits when both sides have some (else every hit, marked *).
Usage: slice_trash.py DB REF_JSON KEY INSTANCE[,INSTANCE...]"""
import json
import sqlite3
import sys
from collections import defaultdict

dbp, refp, key, insts = sys.argv[1], sys.argv[2], int(sys.argv[3]), [int(x) for x in sys.argv[4].split(',')]
db = sqlite3.connect(dbp)
allref = json.load(open(refp))
ref = next(r for r in allref if r['key'] == key)
# Casts per minute alive do not depend on the key level: retail's is pooled over every run in REF_JSON.
pool_casts, pool_min = defaultdict(int), defaultdict(float)
for rr in allref:
    for k, v in rr['rows'].items():
        pool_casts[k] += v['casts']
    for e, m in rr['alive_min'].items():
        pool_min[e] += m
res = []
tanks = set()
for inst in insts:
    enc = db.execute("SELECT id, run_id, opened_ms, ended_ms, result FROM encounter WHERE instance_id = ? AND name = 'The Hoardmonger' "
                     "ORDER BY id DESC LIMIT 1", (inst,)).fetchone()
    if not enc:
        print(f"instance {inst}: no Hoardmonger encounter", file=sys.stderr)
        continue
    eid, run, _, end, result = enc
    roles = {r[0]: r[1] for r in db.execute("SELECT guid, role FROM encounter_player WHERE encounter = ?", (eid,))}
    tanks.update(g for g, ro in roles.items() if ro == 'tank')
    bots = set(roles)
    first = db.execute("SELECT MIN(t) FROM event WHERE run_id = ? AND feature = 'pull' AND type = 'engaged' AND json_extract(payload, '$.instance_id') = ?",
                       (run, inst)).fetchone()[0]
    res.append((inst, first, end, bots, run, result))

life = {}
rows = defaultdict(lambda: dict(casts=0, approx=False, hits=0, amount=0, nt_hits=0, nt_amount=0))
clusters = defaultdict(list)
names = {}
for inst, a, b, bots, run, _ in res:
    q = ("SELECT t, guid, type, payload FROM event WHERE run_id = ? AND feature = 'damage' AND type IN ('taken', 'done') AND t BETWEEN ? AND ?")
    for t, guid, typ, p in db.execute(q, (run, a, b)):
        if guid not in bots:
            continue
        j = json.loads(p)
        if typ == 'taken':
            cg = j.get('source_guid', '')
            if not cg.startswith('Creature'):
                continue
            ent = j.get('source_entry')
            names[ent] = j.get('source')
            k = (inst, cg)
            lo, hi, _e = life.get(k, (t, t, ent))
            life[k] = (min(lo, t), max(hi, t), ent)
            if j.get('outcome') not in ('normal', 'crit', 'block'):
                continue
            sp = j['spell'] or 1
            r = rows[(ent, sp)]
            r['hits'] += 1
            v = (j.get('damage') or 0) + (j.get('absorbed') or 0) - (j.get('staggered') or 0)
            r['amount'] += v
            if guid not in tanks:
                r['nt_hits'] += 1
                r['nt_amount'] += v
            if j.get('kind') not in ('periodic', 'melee') and sp != 1:
                clusters[(inst, cg, sp)].append(t)
        else:
            cg = j.get('target_guid', '')
            if not cg.startswith('Creature'):
                continue
            ent = j.get('target_entry')
            names.setdefault(ent, j.get('target'))
            k = (inst, cg)
            lo, hi, _e = life.get(k, (t, t, ent))
            life[k] = (min(lo, t), max(hi, t), ent)
casted = set()
for inst, a, b, bots, run, _ in res:
    for (p,) in db.execute("SELECT payload FROM event WHERE run_id = ? AND feature = 'timeline' AND type = 'enemy_cast' AND t BETWEEN ? AND ? "
                           "AND json_extract(payload, '$.instance_id') = ?", (run, a, b, inst)):
        j = json.loads(p)
        rows[(j['caster_entry'], j['spell'])]['casts'] += 1
        casted.add((j['caster_entry'], j['spell']))
for (inst, cg, sp), ts in clusters.items():
    ent = int(cg.split('-')[5])
    if (ent, sp) in casted:
        continue
    ts.sort()
    n, last = 0, None
    for t in ts:
        if last is None or t - last > 300:
            n += 1
        last = t
    rows[(ent, sp)]['casts'] += n
    rows[(ent, sp)]['approx'] = True
alive = defaultdict(float)
count = defaultdict(int)
for (inst, cg), v in life.items():
    alive[v[2]] += (v[1] - v[0]) / 60000.0
    count[v[2]] += 1

print(f"ours: instances {insts} (+{key}), {len(res)} run(s); retail: run {ref['run']} +{ref['key']}")
for inst, a, b, _, _, result in res:
    print(f"  instance {inst}: first pull to Hoardmonger end {(b - a) / 1000:.0f} s ({result})")
print("%-22s %7s %-28s | %5s %5s %6s %8s | %5s %5s %6s %8s | %5s %5s" % ("creature", "entry", "ability", "o cst", "o cpm", "o hit",
      "o dmg/ht", "r cst", "rp cpm", "r hit", "r dmg/ht", "cpm", "d/ht"))
nr = len(res) or 1
keys = set(rows)
for k in ref['rows']:
    keys.add(tuple(int(x) for x in k.split(':')))
for ent, sp in sorted(keys):
    o = rows.get((ent, sp), dict(casts=0, approx=False, hits=0, amount=0, nt_hits=0, nt_amount=0))
    r = ref['rows'].get(f'{ent}:{sp}', dict(casts=0, hits=0, amount=0, nt_hits=0, nt_amount=0))
    om, rm = alive.get(ent, 0), ref['alive_min'].get(str(ent), 0)
    ocpm = o['casts'] / om if om else 0
    pm = pool_min.get(str(ent), 0)
    rcpm = pool_casts.get(f'{ent}:{sp}', 0) / pm if pm else 0
    # Damage per hit over the non-tank players' hits when both sides have some (the tanks differ: retail's are other specs),
    # else over every hit (marked *).
    nt = o.get('nt_hits') and r.get('nt_hits')
    oh = (o['nt_amount'] / o['nt_hits'] if nt else o['amount'] / o['hits'] if o['hits'] else 0)
    rh = (r['nt_amount'] / r['nt_hits'] if nt else r['amount'] / r['hits'] if r['hits'] else 0)
    nm = names.get(ent) or ref['names'].get(str(ent)) or '?'
    ab = ref['abil'].get(str(sp)) or ('Melee' if sp in (0, 1) else str(sp))
    print("%-22s %7d %-28s | %5s %5.2f %6.1f %8.0f | %5d %5.2f %6d %8.0f | %5s %5s" % (nm[:22], ent, f"{ab[:20]} {sp}", ('~' if o['approx'] else '') + str(o['casts']),
          ocpm, o['hits'] / nr, oh, r['casts'], rcpm, r['hits'], rh,
          f"{ocpm / rcpm:.2f}" if rcpm and ocpm else '-', (f"{oh / rh:.2f}" + ('' if nt else '*')) if rh and oh else '-'))
print("\ncreature-minutes alive (ours summed over the instances / retail): " + ", ".join(
    f"{names.get(e) or ref['names'].get(str(e))} {alive.get(e, 0):.2f}/{ref['alive_min'].get(str(e), 0):.2f}" for e in sorted(set(alive) | {int(x) for x in ref['alive_min']})
    if e in alive or str(e) in ref['alive_min']))
