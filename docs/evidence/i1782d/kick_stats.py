#!/usr/bin/env python3
"""Kick orders per interruptible spell from one bots-events.sqlite (item 1782).

Per spell: kick orders issued, their final state (landed / cancelled{reason} / refused / missed / expired), own = the
kicks that landed with no order (a record opened `fired`, reason `own`), the casts that went off (Combat|timeline|enemy_cast, a build that emits it), and the heal
those casts did (Combat|timeline|enemy_heal). Party = the order's party number; instance from the enemy events.
Usage: kick_stats.py FILE [--since-ms T]
"""
import json
import sqlite3
import sys
from collections import Counter, defaultdict


def main():
    path = sys.argv[1]
    since = int(sys.argv[sys.argv.index('--since-ms') + 1]) if '--since-ms' in sys.argv else 0
    db = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
    final = {}
    own = set()
    issued = Counter()
    for t, payload in db.execute("select t, payload from event where subsystem='Group' and feature='controller' "
                                 "and type='order' and t >= ? order by id", (since,)):
        p = json.loads(payload)
        if p.get('kind') != 'kick':
            continue
        key = (p.get('party'), p['order_id'], p.get('bot'))
        if p['state'] == 'issued':
            issued[p['spell_name']] += 1
        if p['state'] == 'fired' and p.get('reason') == 'own':
            own.add(key)
        final[key] = p
    owned = Counter()
    names = {}
    for key in own:
        p = final.pop(key)
        owned[p['spell_name']] += 1 if p['state'] == 'landed' else 0
        names[p['spell']] = p['spell_name']
    states = defaultdict(Counter)
    for p in final.values():
        st = p['state'] if not p.get('reason') else f"{p['state']}:{p['reason']}"
        states[p['spell_name']][st] += 1
    casts = Counter()
    heal = Counter()
    gain = Counter()
    for typ, payload in db.execute("select type, payload from event where subsystem='Combat' and feature='timeline' "
                                   "and type in ('enemy_cast','enemy_heal') and t >= ?", (since,)):
        p = json.loads(payload)
        if typ == 'enemy_cast':
            casts[p['spell']] += 1
        else:
            heal[p['spell']] += p['heal']
            gain[p['spell']] += p['gain']
    for p in list(final.values()):
        names[p['spell']] = p['spell_name']
    print(f"{'spell':<20} {'issued':>6} {'landed':>6} {'land%':>6} {'own':>4} {'completed':>9}  other final states")
    for spell, name in sorted(names.items(), key=lambda kv: kv[1]):
        s = states[name]
        n = sum(s.values())
        landed = s.get('landed', 0)
        other = ', '.join(f'{k} {v}' for k, v in sorted(s.items()) if k != 'landed')
        print(f"{name:<20} {n:>6} {landed:>6} {100.0 * landed / n if n else 0:>5.0f}% {owned.get(name, 0):>4} {casts.get(spell, 0):>9}  {other}")
    unordered = {sp: n for sp, n in casts.items() if sp not in names}
    if unordered:
        print('casts that went off of spells with no kick order: '
              + ', '.join(f'{sp} x{n}' for sp, n in sorted(unordered.items(), key=lambda kv: -kv[1])))
    for (payload,) in db.execute("select payload from event where subsystem='Group' and feature='run' and type='end' "
                                 "and t >= ? order by t", (since,)):
        p = json.loads(payload)
        print(f"run instance {p.get('instance_id')}: {p.get('ended_by')} {p.get('done')}/{p.get('total')} bosses, "
              f"{p.get('seconds')} s, deaths {p.get('deaths')}, wipes {p.get('wipes')}, pulls {p.get('pulls')}, killed {p.get('killed')}")
    for spell in sorted(heal):
        print(f"heal spell {spell} ({names.get(spell, '?')}): heal {heal[spell]} effective {gain[spell]}")


if __name__ == '__main__':
    main()
