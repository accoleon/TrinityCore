#!/usr/bin/env python3
"""The staged check's rows from a stack's bot event log, over its last run. usage: rows.py bots-events.sqlite"""
import collections, json, sqlite3, sys, time

c = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
run = c.execute("select max(run_id) from event where feature='pull' and type='route_pull'").fetchone()[0]
t0 = c.execute("select min(t) from event where run_id=? and feature='pull' and type='route_pull'", (run,)).fetchone()[0]
rows = [(t, i, ty, json.loads(p or '{}')) for t, i, ty, p in c.execute(
    "select t, instance_id, type, payload from event where run_id=? and subsystem='Group' and feature='pull' order by t", (run,))]
print('run', run, 'first pull', time.strftime('%F %T', time.localtime(t0 / 1000)), 'pull rows', len(rows))
for ty in ('hold_spot', 'add', 'sight_pull', 'move_refused', 'route', 'route_pull', 'pull', 'chain', 'patrol_wait'):
    found = [r for r in rows if r[2] == ty]
    print('\n%s: %d rows' % (ty, len(found)))
    for k, n in sorted(collections.Counter((r[1], r[3].get('result')) for r in found).items(), key=str):
        print('  instance %s result %s: %d' % (k + (n,)))
    for r in found[:1]:
        print('  first at %.1f s: %s' % ((r[0] - t0) / 1000, json.dumps(r[3])))
print('\ngathers brought to the stand, pulls cleared:')
for t, i, ty, p in rows:
    if (ty == 'chain' and p.get('result') in ('stand', 'gathered')) or (ty == 'pull' and p.get('result') in ('cleared', 'let_go')):
        print('  %7.1f instance %s %s %s chain=%s pull_n=%s deaths=%s' % ((t - t0) / 1000, i, ty, p.get('result'), p.get('chain'), p.get('pull_n'), p.get('deaths')))
for label, where in (('deaths and wipes', "subsystem in ('Group','Combat','Death','Bot') and (type in ('wipe','death','died'))"),
                     ('startup rows', "subsystem='Debug' and feature='startup' and type in ('route_pulls','route_corridors','pull_chains','chain_stands','dungeon_gates','entry_quests')")):
    print('\n%s:' % label)
    q = "select subsystem, feature, type, by, instance_id, t, payload from event where run_id=? and %s order by t" % where
    for s, f, ty, by, i, t, p in c.execute(q, (run,)):
        print('  %7.1f %s.%s.%s by=%s instance=%s %s' % ((t - t0) / 1000, s, f, ty, by, i, (p or '')[:300]))
