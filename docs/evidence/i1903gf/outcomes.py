"""outcomes.py DB RUN: how the gathers of each size ended (`Group.pull.capacity` outcome rows): with a wipe or not, and the members that died from the decision to 15 s after the outcome."""
import sqlite3, sys, json, collections
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2]); n = dict(c.execute("select guid,name from bot")); D = collections.defaultdict(list); W = collections.defaultdict(list); O = []; ask = {}
for t, g, f, ty, p in c.execute("select t,guid,feature,type,payload from event where run_id=? and ((feature='pull' and type='capacity') or (feature='death' and type='died') or (feature='wipe' and type='wipe')) order by t", (R,)):
    if g not in n: continue
    s = n[g][-2:]; d = json.loads(p)
    if ty == 'died': D[s].append(t)
    elif ty == 'wipe' and d.get('result') == 'detected': W[s].append(t)
    elif ty == 'capacity' and d.get('result') == 'decide': ask[s] = (t, d['reason'])
    elif ty == 'capacity' and d.get('result') == 'outcome': O.append((s, ask.get(s, (t, '?')), t, d))
T = collections.defaultdict(lambda: [0, 0, 0, 0])
for s, (a, why), t, d in O:
    k = d['chosen']; b = '1-7' if k < 8 else '8-13' if k < 14 else '14+'; a = min(a, t - int(d.get('fight_s', 0) * 1000)); x = T[s[0], b]
    x[0] += 1; x[1] += any(a <= w <= t + 15000 for w in W[s]); m = sum(a <= q <= t + 15000 for q in D[s]); x[2] += m > 0; x[3] += m
for (l, b), x in sorted(T.items(), key=lambda v: (v[0][0], len(v[0][1]) * 0 + ['1-7', '8-13', '14+'].index(v[0][1]))): print({'t': '+20', 'u': '+24'}[l], b, 'creatures:', x[0], 'gathers,', x[1], 'with a wipe,', x[2], 'with a death,', x[3], 'deaths')
