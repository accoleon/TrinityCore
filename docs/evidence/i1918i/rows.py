#!/usr/bin/env python3
"""The staged check's rows from a stack's bot event log. usage: rows.py bots-events.sqlite"""
import collections, json, sqlite3, sys, time

c = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
run = c.execute("select max(run_id) from event where feature='pull' and type='pull'").fetchone()[0]
t0 = c.execute("select min(t) from event where run_id=? and feature='pull' and type='pull'", (run,)).fetchone()[0]
print('run', run, 'first pull', time.strftime('%F %T', time.localtime(t0 / 1000)))
rows = [(t, i, f, ty, json.loads(p or '{}')) for t, i, f, ty, p in c.execute(
    "select t, instance_id, feature, type, payload from event where run_id=? and subsystem='Group' and feature in ('pull','run') order by t", (run,))]
for name in ('move_refused', 'open_refused'):
    found = [r for r in rows if r[3] == name]
    print('\n%s: %d rows' % (name, len(found)))
    for k, n in sorted(collections.Counter((r[1], r[4].get('kind'), r[4].get('role')) for r in found).items(), key=str):
        print('  instance %s kind %s role %s: %d' % (k + (n,)))
    for keys, n in collections.Counter(tuple(r[4]) for r in found).items():
        print('  fields (%d rows): %s' % (n, ' '.join(keys)))
    for r in found[:2]:
        print('  first:', round((r[0] - t0) / 1000, 1), json.dumps(r[4]))
print('\nchain gathers, clears:')
for t, i, f, ty, p in rows:
    if f == 'pull' and (p.get('result') in ('cleared', 'let_go') and ty == 'pull' or ty == 'chain' and p.get('result') in ('begin', 'stand', 'gathered')):
        print('  %7.1f instance %s %s %s chain=%s pull_n=%s deaths=%s' % ((t - t0) / 1000, i, ty, p.get('result'), p.get('chain'), p.get('pull_n'), p.get('deaths')))
print('\nmember_wait during the first gather of each party (at, why):')
for i in (1, 2):
    end = next(t for t, j, f, ty, p in rows if j == i and ty == 'chain' and p.get('result') == 'gathered')
    got = [p for t, j, f, ty, p in rows if j == i and ty == 'chain' and p.get('result') == 'member_wait' and t <= end]
    print('  instance', i, dict(collections.Counter((p.get('at'), p.get('why')) for p in got)))
