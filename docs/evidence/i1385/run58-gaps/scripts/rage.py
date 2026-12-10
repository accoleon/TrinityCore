"""Fury rage per minute by source over a dummy window (read-only bots-events.sqlite): energizes by spell, auto attacks (the rest
of the rage spent plus the level change), swings per hand, Rampage casts and rage-starved Rampage refusals.
usage: python3 -I rage.py <bots-events.sqlite> <since epoch ms> <window s> <bot> [<bot>...]"""
import collections, json, sqlite3, sys
path, since, win = sys.argv[1], int(sys.argv[2]), float(sys.argv[3])
db = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
for name in sys.argv[4:]:
    (g,) = db.execute('SELECT guid FROM bot WHERE name=?', (name,)).fetchone()
    rows = [(t, f, ty, json.loads(p)) for t, f, ty, p in db.execute(
        "SELECT t, feature, type, payload FROM event WHERE guid=? AND t>=? ORDER BY t", (g, since))]
    hits = [t for t, f, ty, p in rows if f == 'metrics' and ty == 'spellhit' and p.get('victim') == "Raider's Training Dummy"]
    if not hits:
        print(f'{name}: no dummy hits'); continue
    t0 = hits[0]; t1 = t0 + int(win * 1000); m = win / 60
    span = [r for r in rows if t0 <= r[0] < t1]
    rage = [(t, p) for t, f, ty, p in span if f == 'metrics' and ty in ('energize', 'spend') and p.get('power') == 1]
    en = collections.Counter(); n = collections.Counter(); spent = 0
    for t, p in rage:
        if p['change'] > 0: en[p['spell']] += p['change']; n[p['spell']] += 1
        else: spent += -p['change']
    lvl0 = rage[0][1]['after'] - rage[0][1]['change'] if rage else 0
    lvl1 = rage[-1][1]['after'] if rage else 0
    gained = spent + lvl1 - lvl0
    auto = gained - sum(en.values())
    hands = collections.Counter(p.get('hand') for t, f, ty, p in span if f == 'damage' and ty == 'white')
    ramp = sum(1 for t, f, ty, p in span if f == 'rotation' and ty in ('cast_verified', 'cast_unverified') and p.get('spell') == 184367)
    starve = sum(1 for t, f, ty, p in span if f == 'rotation' and ty == 'cast_refused' and p.get('spell') == 184367 and p.get('result') == 'SPELL_FAILED_NO_POWER')
    print(f'{name}: rage gained {gained / 10 / m:.0f}/min (auto attacks {auto / 10 / m:.0f}/min, energizes {sum(en.values()) / 10 / m:.0f}/min), '
          f'spent {spent / 10 / m:.0f}/min; swings/min main {hands["main"] / m:.1f} off {hands["off"] / m:.1f} '
          f'(auto rage per swing {auto / 10 / max(1, hands["main"] + hands["off"]):.2f}); Rampage {ramp / m:.1f}/min, refused no rage {starve}')
    print('   energize ' + ', '.join(f'{s} {v / 10 / m:.0f}/min ({n[s]})' for s, v in en.most_common()))
