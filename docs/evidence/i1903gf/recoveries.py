"""recoveries.py DB RUN: "by state" splits the time after the last member stood up by the `resume_state` in force (? = no row yet); "wait without a hit" is the
seconds of `wait` in which no member and no creature took damage. Each recovery (`recovery.start` to `recovery.resume`): its length after the last member stood up again, the `resume_state` rows in that time,
and the enemies still fighting: the seconds with a creature's damage on a member or a member's damage on a creature, by creature.
No death row before the start leaves the member alive."""
import sqlite3, sys, json, collections, statistics as st
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2]); n = dict(c.execute("select guid,name from bot")); K = {}; E = collections.defaultdict(list); F = collections.defaultdict(list)
for t, g, f, ty, p in c.execute("""select t,guid,feature,type,payload from event where run_id=? and ((feature='run' and type='keystone') or (feature='death' and type in ('died','revived'))
   or (feature='recovery' and type in ('start','resume','resume_state')) or (feature='wipe')) order by t""", (R,)):
    if g not in n: continue
    s = n[g][-2:]; d = json.loads(p)
    if ty == 'keystone':
        if d.get('result') == 'running': K.setdefault(s, t)
    elif s in K: E[s].append((t, n[g], f, ty, d))
for t, g, ty, p in c.execute("select t,guid,type,payload from event where run_id=? and feature='damage' and type in ('done','taken')", (R,)):
    if g not in n: continue
    d = json.loads(p); e = d.get('target_entry') if ty == 'done' else d.get('source_entry')
    if e: F[n[g][-2:]].append((t, d.get('target') if ty == 'done' else d.get('source'), ty))
T = collections.defaultdict(list)
for s in sorted(E):
    dead = set(); a = None; last = None; st8 = []; cur = '?'; hist = []; F[s].sort()
    def close(t, how):
        if a is None or last is None or dead or last < a: return
        sec = (t - last) / 1000; w = [x for x in F[s] if last <= x[0] <= t]; on = {int(x[0] / 1000) for x in w if x[2] == 'taken'}; both = {int(x[0] / 1000) for x in w}
        by = collections.Counter(); quiet = 0; q = [h for h in hist if h[0] <= last][-1:] + [h for h in hist if last < h[0] < t]; q = [(max(h[0], last), h[1]) for h in q] or [(last, '?')]
        for (x0, name), x1 in zip(q, [h[0] for h in q[1:]] + [t]):
            by[name] += (x1 - x0) / 1000
            if name == 'wait': quiet += sum(k not in both for k in range(int(x0 / 1000), int(x1 / 1000)))
        T[s[0]].append((sec, len(both), quiet))
        print(f"{s} from {(a-K[s])/1000:.0f}, all alive {(last-K[s])/1000:.0f}, {how} {(t-K[s])/1000:.0f}: {sec:.0f} s; fighting {len(both)} s, hit in {len(on)} s; by state {({k: round(v) for k, v in by.items()})}; wait without a hit {quiet} s", dict(collections.Counter(x[1] for x in w).most_common(3)), '| states:', '; '.join(st8)[:330])
    for t, m, f, ty, d in E[s]:
        if ty == 'died': dead.add(m)
        elif ty == 'revived': dead.discard(m); last = t; st8 = []
        elif ty == 'start':
            if a is None: a = t; st8 = []; hist = []
        elif ty == 'resume_state': hist.append((t, d.get('state'))); st8.append(f"{(t-K[s])/1000:.0f} {d.get('state')} {(d.get('lacking') or '')[:60]}")
        elif ty == 'resume': close(t, 'resumed'); a = None
        elif f == 'wipe' and d.get('result') in ('end', 'ended', 'gave_up'): a = None
    if a is not None and E[s]: close(E[s][-1][0], 'open at the last row')
for l, x in T.items():
    q = sorted(v[0] for v in x); print({'t': '+20', 'u': '+24'}[l], len(q), 'recoveries, seconds after the last member is alive: median %.0f, longest %.0f; over 30 s %d; with a fight of 5 s or more in it %d; wait without a hit over 10 s %d (longest %d)' % (st.median(q), q[-1], sum(v > 30 for v in q), sum(v[1] >= 5 for v in x), sum(v[2] > 10 for v in x), max(v[2] for v in x)))
