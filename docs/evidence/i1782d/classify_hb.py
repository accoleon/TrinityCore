#!/usr/bin/env python3
"""Each Healing Breeze 1297696 kick order of a bots-events.sqlite: issue, final state, and what followed on the caster.

Columns: party, order, bot, caster guid, cast_id at issue (0 = predicted), due_in_ms at issue, final state:reason, ms from
issue to the final state, due_in_ms at the final state, the next Healing Breeze order on the same caster and party and its
final state (a cast that came later), and the class (the rule in the printed legend).
Usage: classify_hb.py FILE [--spell N] [--since-ms T]
"""
import json
import sqlite3
import sys


def main():
    path = sys.argv[1]
    spell = int(sys.argv[sys.argv.index('--spell') + 1]) if '--spell' in sys.argv else 1297696
    since = int(sys.argv[sys.argv.index('--since-ms') + 1]) if '--since-ms' in sys.argv else 0
    db = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
    orders = {}
    for t, payload in db.execute("select t, payload from event where subsystem='Group' and feature='controller' "
                                 "and type='order' and t >= ? order by id", (since,)):
        p = json.loads(payload)
        if p.get('kind') != 'kick' or p.get('spell') != spell:
            continue
        key = (p['party'], p['order_id'])
        o = orders.setdefault(key, {'issued_t': t, 'issue': p})
        o['final'] = p
        o['final_t'] = t
    rows = sorted(orders.values(), key=lambda o: o['issued_t'])
    for o in rows:
        i, f = o['issue'], o['final']
        nxt = next((n for n in rows if n['issued_t'] >= o['final_t'] and n is not o
                    and n['issue']['party'] == i['party'] and n['issue']['caster_guid'] == i['caster_guid']), None)
        state = f['state'] + (':' + f['reason'] if f['reason'] else '')
        if f['state'] == 'landed':
            cls = 'landed'
        elif f['reason'] == 'caster_dead':
            cls = 'predicted cast, caster died before it started' if not f['cast_id'] else 'caster died mid-cast'
        elif f['reason'] == 'not_cast':
            cls = ('cast held past due+2 s, re-predicted and re-ordered' if nxt and nxt['issued_t'] - o['final_t'] < 1000
                   else 'predicted cast never came')
        else:
            cls = state
        nxt_s = f"#{nxt['issue']['order_id']} {nxt['final']['state']}" if nxt else '-'
        print(f"p{i['party']} #{i['order_id']:<3} {i['bot']:<12} caster {i['caster_guid']:<4} cast_id {i['cast_id']:<6} "
              f"due_in {i['due_in_ms']:>5} -> {state:<22} after {o['final_t'] - o['issued_t']:>5} ms "
              f"(due_in {f['due_in_ms']:>6}) next {nxt_s:<14} | {cls}")


if __name__ == '__main__':
    main()
