"""How many creatures each committed route pull of ours brings, and where the tank stands for it.

usage: first_gather.py DB RUN
For every Group.pull.pull `pulling` that follows a route_pull row, before The Hoardmonger: the creatures first damaged from that commit to the next
commit, and the stand (the tank's median place over its pull rows from 15 s after the commit). Medians over parties; a wiped pull counts again."""
import collections, json, math, sqlite3, statistics as st, sys
import clock
db, run = sys.argv[1], int(sys.argv[2]); c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); R = collections.defaultdict(list)
for sfx, end, why, F, _ in clock.ours(db, run):
    t0 = next(t for t, in c.execute("select min(e.t) from event e join bot b using(guid) where run_id=? and b.name like ? and feature='run' and type='keystone' and json_extract(payload,'$.result')='running' and json_extract(payload,'$.level')=24", (run, '%' + sfx)))
    rows = [((t - t0) / 1000, ty, x, y, json.loads(p)) for t, ty, x, y, p in c.execute("select e.t,type,x,y,payload from event e join bot b using(guid) where run_id=? and b.name like ? and feature='pull' and type in('route_pull','pull','engaged','add') and e.t>=? order by e.t", (run, '%' + sfx, t0))]
    cur = None; P = []
    for t, ty, x, y, p in rows:
        if t > end: break
        if ty == 'route_pull': cur = p['route_pull']
        elif ty == 'pull' and p.get('result') == 'pulling': P.append([cur, t, []]); cur = None
        elif ty in ('engaged', 'add') and P and p.get('entry') not in clock.SUMMONS: P[-1][2].append((p.get('entry'), p.get('x'), p.get('y'), x, y))
    for i, (n, t, e) in enumerate(P):
        t2 = P[i + 1][1] if i + 1 < len(P) else end
        new = [k for k, v in F.items() if t <= v[0] < t2]
        pos = [(x, y) for (s, _, x, y, _) in rows if t + 15 <= s < t2]
        if n: R[n].append((len(new), t, st.median(p[0] for p in pos) if pos else None, st.median(p[1] for p in pos) if pos else None))
print('| route pull opened | parties | at s | creatures it brought: median (least-most) | stand |\n|---|---|---|---|---|')
for n, v in sorted(R.items()):
    q = [a for a in v if a[2] is not None]
    print(f"| {n} | {len(v)} | {st.median(a[1] for a in v):.0f} | {st.median(a[0] for a in v):.0f} ({min(a[0] for a in v)}-{max(a[0] for a in v)}) | {f'({st.median(a[2] for a in q):.0f}, {st.median(a[3] for a in q):.0f})' if q else '-'} |")
