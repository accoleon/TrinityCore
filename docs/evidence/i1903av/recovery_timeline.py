#!/usr/bin/env python3
"""One slice run's death and wipe recoveries from its telemetry database (bots-events.sqlite).

Per recovery (`Group.recovery.start` .. `Group.recovery.resume`): the deaths, each corpse's call (`Group.recovery.call`),
the release and revive (`Combat.death.revived`), the resurrections (`Combat.rotation.resurrect what=raised`), the
regroup point (`Group.recovery.point`), the run-backs (`Group.recovery.arrived` / `skip` / `relocated`, the nav-link
hops `Travel.navlink.*` of the runners), the resume and the next pull (`Group.pull.pull result=pulling`). Prints the
timeline and one summary line per recovery: first death to resume, and first death to the next pull.

usage: recovery_timeline.py <bots-events.sqlite> [since_epoch_ms] [name_suffix] [until_epoch_ms]

name_suffix keeps one party of a wave staged with `--suffix X` (bot names ending in X).
"""
import json, sqlite3, sys
from datetime import datetime, timezone, timedelta

db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
since = int(sys.argv[2]) if len(sys.argv) > 2 else 0
suffix = sys.argv[3] if len(sys.argv) > 3 else ''
until = int(sys.argv[4]) if len(sys.argv) > 4 else 1 << 62
PST = timezone(timedelta(hours=-8))

rows = db.execute("""
select e.t, coalesce(b.name, ''), e.subsystem || '.' || e.feature || '.' || e.type, e.payload, e.x, e.y, e.z
from event e left join bot b on b.guid = e.guid
where e.t >= ? and e.t < ? and (
  (e.subsystem = 'Group' and e.feature in ('recovery', 'wipe'))
  or (e.subsystem = 'Combat' and e.feature = 'death' and e.type in ('died', 'revived', 'held'))
  or (e.subsystem = 'Combat' and e.feature = 'rotation' and e.type = 'resurrect' and e.payload like '%"raised"%')
  or (e.subsystem = 'Group' and e.feature = 'pull' and e.type = 'pull' and e.payload like '%"pulling"%')
  or (e.subsystem = 'Travel' and e.feature = 'navlink' and e.payload like '%run_back%'))
order by e.t, e.id""", (since, until)).fetchall()

def hms(t):
    return datetime.fromtimestamp(t / 1000, PST).strftime('%H:%M:%S')

KEEP = ('call', 'carrier', 'why', 'state', 'seconds', 'route_goal', 'route_points', 'route_at', 'yd', 'how', 'dead_ms',
        'target', 'spell', 'in_combat', 'killer_name', 'rule', 'dead', 'wipe', 'buffs_missing', 'lacking', 'picker', 'name',
        'pull_n', 'result', 'anchor', 'stalled_ms', 'run_backs', 'bound')

open_rec = None
summaries = []
last_death = None
deaths_at_last = 0
for t, name, kind, payload, x, y, z in rows:
    if suffix and not name.endswith(suffix):
        continue
    p = json.loads(payload)
    if kind == 'Combat.death.held' and p.get('rule') not in ('RecoveryRelease',):
        continue
    brief = {k: p[k] for k in KEEP if k in p}
    print(f"{hms(t)} {name:12s} {kind:28s} ({x:.0f},{y:.0f},{z:.0f}) {json.dumps(brief)}")
    if kind == 'Combat.death.died' and open_rec is None:
        deaths_at_last = deaths_at_last + 1 if last_death == t else 1
        last_death = t
    if kind == 'Group.recovery.start':
        # The death that opens a recovery is written in the same tick, just before the start row.
        near = last_death is not None and t - last_death <= 1000
        open_rec = {'start': t, 'first_death': last_death if near else None, 'resume': None, 'pull': None, 'wipe': False,
                    'deaths': deaths_at_last if near else 0}
        continue
    if open_rec is not None:
        if kind == 'Combat.death.died':
            open_rec['deaths'] += 1
            open_rec['first_death'] = open_rec['first_death'] or t
        if kind == 'Group.wipe.wipe' and p.get('result') == 'detected':
            open_rec['wipe'] = True
        if kind == 'Group.recovery.resume':
            open_rec['resume'] = t
        if kind == 'Group.pull.pull' and open_rec['resume'] and not open_rec['pull']:
            open_rec['pull'] = t
            summaries.append(open_rec)
            open_rec = None
    elif kind == 'Combat.death.died':
        pass
if open_rec is not None:
    summaries.append(open_rec)

# The next engagement: the first `Group.pull.engaged` row of the party's bots at or after the resume (a chained gather
# that goes on after the resume engages without a new `pull` row).
def next_engage(resume):
    for (t,) in db.execute("""
select e.t from event e left join bot b on b.guid = e.guid
where e.t >= ? and e.subsystem = 'Group' and e.feature = 'pull' and e.type = 'engaged' and coalesce(b.name, '') like ?
order by e.t limit 1""", (resume, '%' + suffix)):
        return t
    return None

print()
for s in summaries:
    d0 = s['first_death'] or s['start']
    res = f"{(s['resume'] - d0) / 1000:.0f} s" if s['resume'] else 'not resumed'
    nxt = f"{(s['pull'] - d0) / 1000:.0f} s" if s['pull'] else 'no pull yet'
    eng = next_engage(s['resume']) if s['resume'] else None
    nen = f"{(eng - d0) / 1000:.0f} s" if eng else 'no engagement yet'
    print(f"recovery at {hms(d0)}: {'wipe' if s['wipe'] else 'death(s)'}, {s['deaths']} death(s); first death to resume {res}; "
          f"first death to next pull {nxt}; first death to next engagement {nen}")
