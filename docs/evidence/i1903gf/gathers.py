"""gathers.py DB RUN: the `Group.pull.capacity` decide rows per party in time order: chosen of ceiling, the reason and the projected first death. A decision repeated within 3 s counts once."""
import sqlite3, sys, json, collections
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2]); n = dict(c.execute("select guid,name from bot")); K = {}; P = collections.defaultdict(list)
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
    if json.loads(p).get('result') == 'running' and g in n: K.setdefault(n[g][-2:], t)
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='pull' and type='capacity' order by t", (R,)):
    d = json.loads(p); s = n.get(g, '??')[-2:]
    if d.get('result') != 'decide' or s not in K or t < K[s]: continue
    x = ((t - K[s]) / 1000, d['chosen'], d['ceiling'], d['reason'], d.get('proj_survival_s'))
    if P[s] and x[0] - P[s][-1][0] < 3 and x[1:4] == P[s][-1][1:4]: continue
    P[s].append(x)
for l in 'tu':
    A = [x for s, v in P.items() if s[0] == l for x in v[1:]]
    print({'t': '+20', 'u': '+24'}[l], len(A), 'decisions after the first; forced', sum(x[3] == 'forced' for x in A), '; projected death at 0 s', sum(x[3] == 'forced' and x[4] == 0 for x in A), '; chosen', sum(x[1] for x in A), 'of', sum(x[2] for x in A))
for s, v in sorted(P.items()):
    print(s, 'first %d of %d' % v[0][1:3], '| second', '%d of %d at %.0f s' % (v[1][1], v[1][2], v[1][0]) if len(v) > 1 else '-', '|', ' '.join('%.0f:%d/%d%s' % (x[0], x[1], x[2], '' if x[3] == 'capacity' else '(%s %s)' % (x[3], x[4])) for x in v))
