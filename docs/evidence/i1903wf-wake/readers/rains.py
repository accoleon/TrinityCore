"""rains.py ARCHIVE...: for each ridge party with a Restoration Shaman, from the key's start to its boss: rains pressed (444995, 73920), rain pulses 73921 (distinct moments), Chain Heal and Healing Wave casts,
`set_rain` refusals, and all of it a minute of the pack (from the first blow to the boss)."""
from common import *
for k, v in KEYS.items():
    h = [g for g in guids(k) if MEMBERS[g][2] == 264]
    if not h or v[0][-1] < 'h': continue
    h = h[0]; b = c.execute("select min(b.begin_ms) from creature_combat b join unit u on u.id=b.unit where b.run_id=? and b.instance_id=? and u.name='Sentinel of Winter' and b.begin_ms>=?", (v[1], v[2], v[3])).fetchone()[0]
    if not b: print(v[0], 'boss not begun'); continue
    KEYS[k][4] = b; first = blows(k); first = first[0] if first else v[3]; mins = (b - first) / 60000
    cast = [q.get('spell') for t in ('cast', 'cast_unverified') for _, _, q in rows(k, 'rotation', t, guid=h)]
    press = sum(q['spell'] in (444995, 73920) for _, _, q in rows(k, 'rotation', 'cast_unverified', guid=h)) + sum(q['spell'] in (444995, 73920) for _, _, q in rows(k, 'rotation', 'cast_verified', guid=h))
    pulse = c.execute("select count(distinct t/100) from heal_done where guid=? and spell=73921 and t between ? and ?", (h, v[3], b)).fetchone()[0]
    heals = c.execute("select count(distinct t/300) from heal_done where guid=? and spell in (1064,77472) and t between ? and ?", (h, v[3], b)).fetchone()[0]
    held = [(round(sec(k, t)), q.get('why')) for t, _, q in rows(k, 'rotation', 'cast', guid=h) if q.get('what') == 'not_cast' and q.get('why') in ('set_rain', 'area')]
    print(v[0], f'{mins:.2f} min of fight, pressed {press}, pulses {pulse}, a minute {pulse / mins:.1f}, Chain Heal/Healing Wave {heals}, held', held)
