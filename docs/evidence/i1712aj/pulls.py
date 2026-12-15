#!/usr/bin/env python3
"""Per Twin Fangs pull: deaths by ability, Stone Breaker slams soaked or shattered per set, the slam's tank and its
distance, the tank swaps, venom pool entries and exit times.

Usage: pulls.py EVENTS_SQLITE SERVER_LOG [ENCOUNTER_ID ...]
Pool: a player in the arena (within 80 yd of (640, 0)) below z 466.0 (the venom surface is z 466.2, the platform
z 468.4) is in the venom; it has left once it stands at z 467.5 or higher. Bed: below z 450.
"""
import json
import re
import sqlite3
import sys
from collections import defaultdict

db, log, *only = sys.argv[1:]
con = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
encs = con.execute("select id, instance_id, opened_ms, ended_ms, result from encounter where encounter_id=3421 order by id").fetchall()
if only:
    encs = [e for e in encs if str(e[0]) in only]

# Server.log lines per instance, in order: 'boot' resets the run (instance ids restart).
slam_re = re.compile(r'\[3421 t=([\d.]+)s i(\d+)\] Ithraz \(257368\) casts (\d+) Stone Breaker on \S+ - (.*)')
lines = defaultdict(list)
for line in open(log, errors='replace'):
    m = slam_re.search(line)
    if m:
        lines[int(m.group(2))].append((float(m.group(1)), int(m.group(3)), m.group(4)))

names = {g: n for g, n in con.execute("select guid, name from bot")}
for enc_id, inst, t0, t1, result in encs:
    print(f"=== encounter {enc_id} (instance {inst}) {result} {(t1 - t0) / 1000:.1f} s")
    deaths = con.execute("select spell, killer_name, count(*) from encounter_death where encounter=? group by 1, 2 order by 3 desc",
                         (enc_id,)).fetchall()
    print("deaths:", sum(d[2] for d in deaths), ", ".join(f"{d[1]} {d[0]} x{d[2]}" for d in deaths) or "-")
    for g, t, spell in con.execute("select guid, t_ms, spell from encounter_death where encounter=? order by t_ms", (enc_id,)):
        print(f"  death {names.get(g, g)} t={(t - t0) / 1000 if t > 1e12 else t / 1000:.1f} spell {spell}")
    # Slams per set from the script lines.
    sets = []
    for t, spell, text in lines.get(inst, []):
        if not (t0 / 1000 - 5 < t0 / 1000 + t):  # always true; t is from the pull
            continue
        if spell == 1288538:
            m = re.match(r'slam (\d) of 3 at \(([-\d.]+), ([-\d.]+), ([-\d.]+)\), tank (\S+) ([\d.]+) yd away', text)
            if m:
                if m.group(1) == '1':
                    sets.append([])
                sets[-1].append({'t': t, 'z': float(m.group(4)), 'tank': m.group(5), 'yd': float(m.group(6)), 'shatter': False})
        elif spell == 1289153 and sets and sets[-1]:
            sets[-1][-1]['shatter'] = True
    for i, s in enumerate(sets, 1):
        soaked = sum(1 for x in s if not x['shatter'])
        print(f"  set {i} t={s[0]['t']:.1f}: tank {s[0]['tank']}, soaked {soaked}/{len(s)}, shattered {len(s) - soaked}; "
              + "; ".join(f"slam z {x['z']:.1f} tank {x['yd']:.1f} yd{' SHATTER' if x['shatter'] else ''}" for x in s))
    # Damage taken per Stone Breaker spell.
    for spell in (1310371, 1289153):
        amt, hits = con.execute("select coalesce(sum(amount),0), coalesce(sum(hits),0) from encounter_spell where encounter=? and spell=? and kind='taken'",
                                (enc_id, spell)).fetchone()
        print(f"  {spell}: {amt} taken, {hits} hits")
    # Tank swaps and slam soak walks.
    members = {g for (g,) in con.execute("select guid from encounter_player where encounter=?", (enc_id,))}
    swaps = con.execute("select (t-?)/1000.0, guid, payload from event where subsystem='Combat' and feature='encounter' and type='tank_swap' "
                        "and t between ? and ? order by t", (t0, t0, t1)).fetchall()
    for t, g, p in swaps:
        if g not in members:
            continue
        p = json.loads(p)
        print(f"  swap t={t:.1f} {names.get(g, g)} takes {p['boss']} from {p['from']} ({p['why']}, {p['from_stacks']} stacks) {p['result']}")
    # Venom pool entries.
    players = [g for (g,) in con.execute("select guid from encounter_player where encounter=?", (enc_id,))]
    entries = []
    for g in players:
        inside = None
        bed = False
        for t, x, y, z in con.execute("select t, x, y, z from event where guid=? and t between ? and ? and z is not null order by t",
                                      (g, t0, t1)):
            if (x - 640) ** 2 + y ** 2 > 80 ** 2:
                continue
            if inside is None and z < 466.0:
                inside, bed = t, z < 450
            elif inside is not None:
                bed = bed or z < 450
                if z >= 467.5:
                    entries.append((names.get(g, g), (inside - t0) / 1000, (t - inside) / 1000, bed))
                    inside = None
        if inside is not None:
            entries.append((names.get(g, g), (inside - t0) / 1000, None, bed))
    left = [e[2] for e in entries if e[2] is not None]
    left.sort()
    med = left[len(left) // 2] if left else None
    print(f"  pool entries {len(entries)} (bed {sum(1 for e in entries if e[3])}), left {len(left)}, "
          f"exit median {med if med is None else round(med, 1)} s, worst {max(left) if left else None}")
    for n, t, d, b in entries:
        print(f"    {n} t={t:.1f} {'bed' if b else 'shallow'} exit {'never' if d is None else f'{d:.1f} s'}")
