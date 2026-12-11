"""Per ranged and healer bot of one Nek'zali pull: idle seconds by cause, active time, out-of-range refusals and
walking-add shares beyond cast range (a Restless Amani share the bot still refuses out of range 2.5 s or more after it
took it).

usage: idle.py <bots-events.sqlite> <encounter id> [--json] [--after S]

--after S counts only the gaps that open S seconds or more into the pull (the opening walk from where the raid
stood when the boss engaged is left out).

A bot is ranged or healer when it logged an `encounter stand` event of kind ranged or healer in the pull. Idle is a
gap of more than 2 s between two cast_verified/cast_unverified events (the pull's start and end bound the first and
last), minus 1.5 s each. A gap's cause is the first of these that it holds (events of the bot inside the gap):
  share_oor   a not_cast out_of_range at a Restless Amani
  no_slot     a stand_release (no_slot, island, slot_no_los) or stand_given_back
  soak        an encounter soak event
  hazard      an avoid hazard event
  stand_walk  an encounter move to its ranged or healer stand
  oor_other   any other not_cast out_of_range
  other       none of the above
"""
import json
import sqlite3
import sys

db = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
enc = int(sys.argv[2])
AFTER_MS = int(float(sys.argv[sys.argv.index('--after') + 1]) * 1000) if '--after' in sys.argv else 0
opened, ended = db.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
players = {g: (n, spec, active) for g, n, spec, active in
           db.execute("select guid, name, spec, active_ms from encounter_player where encounter=?", (enc,))}
kinds = {}
for g, p in db.execute("select guid, payload from event where type='stand' and feature='encounter' and t between ? and ?",
                       (opened, ended)):
    k = json.loads(p).get('kind')
    if k in ('ranged', 'healer'):
        kinds.setdefault(g, k)
CAUSES = ['share_oor', 'no_slot', 'soak', 'hazard', 'stand_walk', 'oor_other', 'other']
rows = []
for g, kind in sorted(kinds.items(), key=lambda x: (x[1], players.get(x[0], ('?',))[0])):
    if g not in players:
        continue
    name, spec, active = players[g]
    ev = [(t, f, ty, json.loads(p)) for t, f, ty, p in db.execute(
        "select t, feature, type, payload from event where guid=? and t between ? and ? and feature in "
        "('rotation','encounter','avoid','target') order by t", (g, opened - 2000, ended))]
    casts = [t for t, f, ty, d in ev if ty in ('cast_verified', 'cast_unverified') and t >= opened]
    idle = dict.fromkeys(CAUSES, 0.0)
    oor = {'amani': 0, 'other': 0}
    for t, f, ty, d in ev:
        if ty == 'cast' and d.get('what') == 'not_cast' and d.get('gate') == 'out_of_range' and t >= opened:
            oor['amani' if d.get('target') == 'Restless Amani' else 'other'] += 1
    for a, b in zip([opened] + casts, casts + [ended]):
        if b - a <= 2000 or a < opened + AFTER_MS:
            continue
        inside = [(t, f, ty, d) for t, f, ty, d in ev if a - 2000 <= t <= b]
        def has(pred):
            return any(pred(f, ty, d) for t, f, ty, d in inside)
        if has(lambda f, ty, d: ty == 'cast' and d.get('what') == 'not_cast' and d.get('gate') == 'out_of_range'
               and d.get('target') == 'Restless Amani'):
            cause = 'share_oor'
        elif has(lambda f, ty, d: ty == 'stand_release' and d.get('why') in ('no_slot', 'island', 'slot_no_los')
                 or ty == 'stand_given_back'):
            cause = 'no_slot'
        elif has(lambda f, ty, d: f == 'encounter' and ty == 'soak'):
            cause = 'soak'
        elif has(lambda f, ty, d: f == 'avoid' and ty == 'hazard'):
            cause = 'hazard'
        elif has(lambda f, ty, d: f == 'encounter' and ty == 'move' and d.get('why') in ('ranged_stand', 'healer_stand')):
            cause = 'stand_walk'
        elif has(lambda f, ty, d: ty == 'cast' and d.get('what') == 'not_cast' and d.get('gate') == 'out_of_range'):
            cause = 'oor_other'
        else:
            cause = 'other'
        idle[cause] += (b - a - 1500) / 1000.0
    shares = [d for t, f, ty, d in ev if ty == 'spread' and t >= opened]
    # A share beyond cast range: after the share the bot still refuses a cast at a Restless Amani out of range more than
    # 2.5 s later, before its next share or target change.
    spread_ts = [(t, d) for t, f, ty, d in ev if ty == 'spread' and t >= opened]
    late = []
    for i, (t0, d0) in enumerate(spread_ts):
        t1 = min([t for t, f, ty, d in ev if t > t0 and (ty == 'spread' or (ty == 'assist' and d.get('what') == 'drop'))]
                 + [t0 + 8000])
        refusals = [d for t, f, ty, d in ev if t0 + 2500 <= t < t1 and ty == 'cast' and d.get('what') == 'not_cast'
                    and d.get('gate') == 'out_of_range' and d.get('target') == 'Restless Amani']
        if refusals:
            late.append(dict(at_s=round((t0 - opened) / 1000.0, 1), how=d0.get('how'), victim_yd=round(d0.get('victim_yd', 0), 1),
                             refusals=len(refusals), distance=round(refusals[0].get('distance', 0), 1),
                             max_range=refusals[0].get('max_range')))
    far = [round(d['victim_yd'], 1) for d in shares if d.get('victim_yd', 0) > 41.0]
    # A share assigned beyond cast range: the add stands farther than the bot's cast range (the least max_range of its
    # out-of-range refusals at a Restless Amani, else of any of 20 yd or more, else 42.625) when the bot takes it.
    ranges = [d.get('max_range') for t, f, ty, d in ev if ty == 'cast' and d.get('what') == 'not_cast'
              and d.get('gate') == 'out_of_range' and d.get('target') == 'Restless Amani' and (d.get('max_range') or 0) >= 20]
    ranges = ranges or [d.get('max_range') for t, f, ty, d in ev if ty == 'cast' and d.get('what') == 'not_cast'
                        and d.get('gate') == 'out_of_range' and (d.get('max_range') or 0) >= 20]
    cast_range = min(ranges) if ranges else 42.625
    beyond = [round(d.get('victim_yd', 0), 1) for d in shares if d.get('victim_yd', 0) > cast_range]
    releases = {}
    for t, f, ty, d in ev:
        if ty == 'stand_release' and t >= opened:
            k = d.get('why') + ':' + d.get('target', '')
            releases[k] = releases.get(k, 0) + 1
    gb = sum(1 for t, f, ty, d in ev if ty == 'stand_given_back' and t >= opened)
    rows.append(dict(name=name, kind=kind, spec=spec, active_s=round(active / 1000.0, 1),
                     idle={k: round(v, 1) for k, v in idle.items()}, idle_total=round(sum(idle.values()), 1),
                     oor_refusals=oor, shares=len(shares), shares_over_41yd=far, shares_out_of_range=late, cast_range=cast_range, shares_assigned_beyond_range=beyond, releases=releases, given_back=gb))
dur = (ended - opened) / 1000.0
if '--json' in sys.argv:
    print(json.dumps(dict(encounter=enc, duration_s=dur, bots=rows), indent=1))
    sys.exit(0)
print(f"encounter {enc}: {dur:.1f} s")
print(f"{'bot':14} {'kind':6} {'active':>6} {'idle':>5} " + ' '.join(f'{c:>10}' for c in CAUSES)
      + "  oor(amani/other) shares far_shares releases")
for r in rows:
    print(f"{r['name']:14} {r['kind']:6} {r['active_s']:6.1f} {r['idle_total']:5.1f} "
          + ' '.join(f"{r['idle'][c]:10.1f}" for c in CAUSES)
          + f"  {r['oor_refusals']['amani']}/{r['oor_refusals']['other']} {r['shares']} {r['shares_over_41yd']} {r['releases']} gb={r['given_back']} beyond={r['shares_assigned_beyond_range']} out_of_range_shares={r['shares_out_of_range']}")
tot = {c: round(sum(r['idle'][c] for r in rows), 1) for c in CAUSES}
print('total idle by cause:', tot)
