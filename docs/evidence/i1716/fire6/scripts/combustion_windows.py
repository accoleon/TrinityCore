#!/usr/bin/env python3
"""Casts of a Fire mage bot inside each Combustion window of one encounter, from a slice's bots-events.sqlite (read-only).
A cast's time is its cast_verified/cast_unverified row's t minus read_ms (the verifier reads the outcome read_ms later).
usage: python3 -I combustion_windows.py <bots-events.sqlite> <encounter id> <bot name> [window s]"""
import json, sqlite3, sys

path, enc, name = sys.argv[1], int(sys.argv[2]), sys.argv[3]
win = float(sys.argv[4]) if len(sys.argv) > 4 else 14.0
db = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
opened, ended = db.execute('SELECT opened_ms, ended_ms FROM encounter WHERE id=?', (enc,)).fetchone()
(g,) = db.execute('SELECT guid FROM bot WHERE name=?', (name,)).fetchone()
NAMES = {11366: 'Pyro', 108853: 'FB', 133: 'Fb', 2948: 'Scorch', 153561: 'Meteor', 190319: 'COMB', 1254851: 'FS', 257541: 'PF'}
rows = []
for t, p in db.execute("SELECT t, payload FROM event WHERE guid=? AND feature='rotation' AND type IN ('cast_verified','cast_unverified')"
                       " AND t BETWEEN ? AND ? ORDER BY t", (g, opened - 20000, ended + 20000)):
    p = json.loads(p)
    rows.append((t - int(p.get('read_ms', 0) or 0), int(p['spell'])))
rows.sort()
rows = [r for r in rows if opened - 2000 <= r[0] <= ended]
for c, s in rows:
    if s != 190319:
        continue
    w = [(round((t - c) / 1000, 1), NAMES.get(x, x)) for t, x in rows if c < t < c + win * 1000]
    pyro = sum(1 for _, x in w if x == 'Pyro')
    print(f'{name} Combustion at {(c - opened) / 1000:.1f} s: Pyroblast {pyro}, Fire Blast {sum(1 for _, x in w if x == "FB")}, '
          f'Fireball {sum(1 for _, x in w if x == "Fb")} within {win:.0f} s')
    print('   ' + ' '.join(f'{d}:{x}' for d, x in w))
