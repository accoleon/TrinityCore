#!/usr/bin/env python3
"""extra.py : update rate of the dungeon maps over the BotPerf windows inside the key, and the tank's damage taken per key by kind and spell in the four sets."""
import collections, re, sqlite3, statistics as st
D = ('s1-with', 's2-without', 's3-without', 's4-with'); T = {}; K = {}
print('updates a second and dungeon map (60 s windows ending 60..300 s after the keys start)')
for d in D:
    db = sqlite3.connect(d + '/ev.sqlite'); t0 = st.median(x[0] for x in db.execute('select started_ms from keystone_run')) / 1000
    for name in ('map_update_dungeon', 'unit_aura_update'):
        w = []
        for l in open(d + '/set/perf.txt'):
            m = re.match(r'(\d+) BOTPERF (\w+) .*calls=(\d+) acted=(\d+)', l)
            if m and m[2] == name and 60 <= int(m[1]) - t0 <= 300: w.append((int(int(m[1]) - t0), int(m[3])))
        w = list(dict(w).items())
        if name == 'map_update_dungeon': print(f'  {d:<12}{sum(c for _, c in w) / (len(w) * 60 * 14):6.1f}   windows ending at {[t for t, _ in w]}')
        else: print(f'  {"":<12}looks at a player\'s auras: {sum(c for _, c in w) / (len(w) * 60 * 70):6.1f} a second and bot')
    tanks = {g for g, r in db.execute('select guid, role from keystone_member') if str(r).lower().startswith('t')}
    T[d] = collections.Counter()
    for inst, s in db.execute('select instance_id, started_ms from keystone_run').fetchall():
        for g, k, sp, dmg in db.execute('select guid, kind, spell, damage from damage_taken where instance_id=? and t between ? and ?', (inst, s, s + 250000)):
            if g in tanks: T[d][k, sp] += dmg or 0
print('\ntank damage taken, M a key, over 250 s, by kind and spell (largest 10)\n' + f'{"":<22}' + ''.join(f'{d:>12}' for d in D))
tot = collections.Counter()
for c in T.values(): tot.update(c)
for k, _ in tot.most_common(10): print(f'{str(k):<22}' + ''.join(f'{T[d][k] / 14e6:12.2f}' for d in D))
