"""Per ranged and healer bot of one pull: the seconds with no cast, channel or global cooldown running, from the
server's own `metrics idle_gap` events (BotEncounterReport::OnCast), split by what the bot did in each gap, plus the
healer stand walks (count, summed and longest yards, by trigger and by what came before).

usage: gaps.py <bots-events.sqlite> <encounter id> [--json]

A gap's cause is the first of these that the bot's own events inside it (from 0.5 s before) hold:
  soak         an encounter soak event
  hazard       an avoid hazard event (not its clear line)
  stand_walk   an encounter move to its ranged or healer stand
  follow       a follow start (the bot walks after the tank)
  threat_hold  a target threat_hold line that holds the bot's damage (hold_ceiling, hold_no_threat) or one in force
               when the gap opened (the last threat_hold line before the gap is a hold)
  share_oor    a not_cast out_of_range at a Restless Amani
  oor_other    any other not_cast out_of_range
  gate:<name>  any other not_cast gate (the most frequent in the gap)
  moving       a steer leg or move of another layer
  no_target    an assist drop with no attack after it in the gap
  none         nothing: the rotation weighed no spell
The closing gap (the last cast to the pull's end) is not counted.
"""
import json
import sqlite3
import sys
from collections import Counter

db = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
enc = int(sys.argv[2])
opened, ended = db.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
players = {g: (n, spec, active) for g, n, spec, active in
           db.execute("select guid, name, spec, active_ms from encounter_player where encounter=?", (enc,))}
kinds = {}
for g, p in db.execute("select guid, payload from event where type='stand' and feature='encounter' and t between ? and ?",
                       (opened, ended)):
    k = json.loads(p).get('kind')
    if k in ('ranged', 'healer'):
        kinds.setdefault(g, k)
CAUSES = ['soak', 'hazard', 'stand_walk', 'follow', 'threat_hold', 'share_oor', 'oor_other', 'gate', 'moving', 'no_target', 'none']
rows = []
for g, kind in sorted(kinds.items(), key=lambda x: (x[1], players.get(x[0], ('?',))[0])):
    if g not in players:
        continue
    name, spec, active = players[g]
    ev = [(t, f, ty, json.loads(p)) for t, f, ty, p in db.execute(
        "select t, feature, type, payload from event where guid=? and t between ? and ? and feature in "
        "('rotation','encounter','avoid','target','follow','steer','metrics') and type not in "
        "('spellhit','energize','spend','set_bonus','clearcasting_roll','clearcasting_gain','arcane_read') order by t",
        (g, opened - 2000, ended))]
    idle = dict.fromkeys(CAUSES, 0.0)
    gates = Counter()
    for t, f, ty, d in ev:
        if ty != 'idle_gap' or d['to_t'] < opened:
            continue
        a, b = max(d['from_t'], opened), d['to_t']
        inside = [(t2, f2, ty2, d2) for t2, f2, ty2, d2 in ev if a - 500 <= t2 <= b]
        def has(pred):
            return any(pred(f2, ty2, d2) for t2, f2, ty2, d2 in inside)
        notcast = [d2 for t2, f2, ty2, d2 in inside if ty2 == 'cast' and d2.get('what') == 'not_cast']
        if has(lambda f2, ty2, d2: f2 == 'encounter' and ty2 == 'soak'):
            cause = 'soak'
        elif has(lambda f2, ty2, d2: f2 == 'avoid' and ty2 == 'hazard' and d2.get('what') != 'clear'):
            cause = 'hazard'
        elif has(lambda f2, ty2, d2: f2 == 'encounter' and ty2 == 'move' and d2.get('why') in ('ranged_stand', 'healer_stand')):
            cause = 'stand_walk'
        elif has(lambda f2, ty2, d2: f2 == 'follow' and d2.get('state') == 'following'):
            cause = 'follow'
        elif has(lambda f2, ty2, d2: ty2 == 'threat_hold' and str(d2.get('what', '')).startswith('hold')) or str(
                next((d2.get('what', '') for t2, f2, ty2, d2 in reversed(ev) if ty2 == 'threat_hold' and t2 < a), '')).startswith('hold'):
            cause = 'threat_hold'
        elif any(d2.get('gate') == 'out_of_range' and d2.get('target') == 'Restless Amani' for d2 in notcast):
            cause = 'share_oor'
        elif any(d2.get('gate') == 'out_of_range' for d2 in notcast):
            cause = 'oor_other'
        elif notcast:
            cause = 'gate'
            gates[Counter(d2.get('gate') for d2 in notcast).most_common(1)[0][0]] += (b - a) / 1000.0
        elif has(lambda f2, ty2, d2: f2 in ('steer', 'encounter') and ty2 in ('leg', 'move')):
            cause = 'moving'
        elif has(lambda f2, ty2, d2: ty2 == 'assist' and d2.get('what') == 'drop'):
            cause = 'no_target'
        else:
            cause = 'none'
        idle[cause] += (b - a) / 1000.0
    walks = [d for t, f, ty, d in ev if f == 'encounter' and ty == 'stand_walk' and t >= opened]
    rows.append(dict(name=name, kind=kind, spec=spec, active_s=round(active / 1000.0, 1),
                     idle={k: round(v, 1) for k, v in idle.items()}, idle_total=round(sum(idle.values()), 1),
                     gates={k: round(v, 1) for k, v in gates.most_common()},
                     walks=len(walks), walk_yd=round(sum(w.get('dest_yd', 0) for w in walks), 1),
                     walk_max_yd=round(max([w.get('dest_yd', 0) for w in walks] or [0]), 1),
                     walk_triggers=dict(Counter(w.get('trigger') for w in walks))))
dur = (ended - opened) / 1000.0
if '--json' in sys.argv:
    print(json.dumps(dict(encounter=enc, duration_s=dur, bots=rows), indent=1))
    sys.exit(0)
print(f"encounter {enc}: {dur:.1f} s")
print(f"{'bot':14} {'kind':6} {'spec':22} {'active':>6} {'idle':>5} " + ' '.join(f'{c:>10}' for c in CAUSES) + '  walks yd max triggers / gates')
for r in rows:
    print(f"{r['name']:14} {r['kind']:6} {r['spec']:22} {r['active_s']:6.1f} {r['idle_total']:5.1f} "
          + ' '.join(f"{r['idle'][c]:10.1f}" for c in CAUSES)
          + f"  {r['walks']} {r['walk_yd']} {r['walk_max_yd']} {r['walk_triggers']} {r['gates']}")
for k in ('ranged', 'healer'):
    tot = {c: round(sum(r['idle'][c] for r in rows if r['kind'] == k), 1) for c in CAUSES}
    print(f'{k} idle by cause:', tot, 'walks', sum(r['walks'] for r in rows if r['kind'] == k),
          'walk_yd', round(sum(r['walk_yd'] for r in rows if r['kind'] == k), 1))
