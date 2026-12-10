"""Casting losses of named bots in one encounter from a slice's bots-events.sqlite (read-only): time alive, time with each
victim (the party-assist `attack` events), casts landed (cast_verified + cast_unverified), casts refused for line of sight
or range, out-of-sight `not_cast` gates, sight-blocked drops, and the Restless Amani seen out of sight 100+ yd below.
The victim at the pull is the target of the bot's first ranged posture or encounter stand row (the pull's engage writes no
assist row), so the time before the first assist row is counted on that target, not as time with no target.
usage: python3 -I casting_loss.py <bots-events.sqlite> <encounter id> <bot name> [<bot name> ...]"""
import collections, json, sqlite3, sys

db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
enc = int(sys.argv[2])
t0, t1 = db.execute('SELECT opened_ms, ended_ms FROM encounter WHERE id=?', (enc,)).fetchone()
print(f'encounter {enc}: {(t1 - t0) / 1000:.1f} s')
print(f'{"bot":10} {"alive_s":>7} {"amani_s":>7} {"boss_s":>6} {"echo_s":>6} {"none_s":>6} {"casts":>5} {"cpm":>5} {"los_ref":>7} {"range_ref":>9} {"oos_gate":>8} {"blocked":>7} {"below":>5}')
for name in sys.argv[3:]:
    row = db.execute('SELECT guid FROM bot WHERE name=?', (name,)).fetchone()
    if not row:
        continue
    g = row[0]
    death = db.execute('SELECT min(t_ms) FROM encounter_death WHERE encounter=? AND guid=?', (enc, g)).fetchone()[0] or t1
    ev = db.execute("SELECT t, feature, type, payload FROM event WHERE guid=? AND t BETWEEN ? AND ? ORDER BY t", (g, t0, death)).fetchall()
    acc, cur, since = collections.Counter(), None, t0
    for t, f, ty, p in ev:
        if t > t0 + 10000:
            break
        p = json.loads(p)
        if (f == 'spacing' and ty == 'posture' and p.get('what') == 'ranged') or (f == 'encounter' and ty == 'stand'):
            cur = p.get('target')
            break
        if f == 'target' and ty == 'assist':
            break
    casts = los = rng = oos = blocked = below = 0
    for t, f, ty, p in ev:
        p = json.loads(p)
        if f == 'target' and ty == 'assist' and p.get('what') in ('attack', 'drop'):
            if cur:
                acc[cur] += t - since
            cur, since = (p.get('target') if p.get('what') == 'attack' else None), t
        elif f == 'target' and ty == 'sight_blocked':
            blocked += 1
            below += 1 if p.get('dz', 0) > 100 else 0
        elif f == 'rotation' and ty in ('cast_verified', 'cast_unverified'):
            casts += 1
        elif f == 'rotation' and ty == 'cast_refused':
            los += p.get('result') == 'SPELL_FAILED_LINE_OF_SIGHT'
            rng += p.get('result') == 'SPELL_FAILED_OUT_OF_RANGE'
        elif f == 'rotation' and ty == 'cast' and p.get('what') == 'not_cast' and p.get('gate') == 'out_of_sight':
            oos += 1
    if cur:
        acc[cur] += death - since
    alive = (death - t0) / 1000
    named = sum(acc.values()) / 1000
    print(f'{name:10} {alive:7.0f} {acc["Restless Amani"] / 1000:7.0f} {acc["Nek\'zali the Soulcoiler"] / 1000:6.0f} {acc["Echo of Jawae"] / 1000:6.0f} '
          f'{alive - named:6.0f} {casts:5d} {casts / alive * 60:5.1f} {los:7d} {rng:9d} {oos:8d} {blocked:7d} {below:5d}')
