"""Our seconds before and after route pull 12 is cleared, and the fights after it, per +24 party.

usage: after12.py DB RUN
Clock and creatures as clock.py. cut: the first Group.pull.pull `cleared` after the first pick of route pull 12. low: seconds with one or two
creatures fighting. The fights list each stretch of fighting seconds after the cut: start-end entry x count."""
import collections, json, sqlite3, statistics as st, sys
import clock
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); T = []; wh = collections.Counter(); n = 0
print('| party | cut s | fight / low / nobody before | boss s | after: s | fight / low / nobody |\n|---|---|---|---|---|---|'); txt = []
for sfx, end, why, F, _ in clock.ours(db, run):
    t0 = next(t for t, in c.execute("select min(e.t) from event e join bot b using(guid) where run_id=? and b.name like ? and feature='run' and type='keystone' and json_extract(payload,'$.result')='running' and json_extract(payload,'$.level')=24", (run, '%' + sfx)))
    cut = p12 = None
    for t, ty, p in c.execute("select e.t,type,payload from event e join bot b using(guid) where run_id=? and b.name like ? and feature='pull' and type in('route_pull','pull') and e.t>=? order by e.t", (run, '%' + sfx, t0)):
        p = json.loads(p)
        if ty == 'route_pull' and p['route_pull'] == 12 and p12 is None: p12 = t
        if p12 and ty == 'pull' and p.get('result') == 'cleared': cut = (t - t0) / 1000; break
    if cut is None or why != 'boss': continue
    al = [[k for k, v in F.items() if v[0] <= s <= v[1]] for s in range(int(end))]
    cnt = lambda a, b: (sum(1 for x in al[a:b] if x), sum(1 for x in al[a:b] if 0 < len(x) <= 2), sum(1 for x in al[a:b] if not x))
    A, B = cnt(0, int(cut)), cnt(int(cut), int(end)); T.append((cut, *A, end, end - cut, *B)); n += 1
    print(f"| {sfx} | {cut:.0f} | {A[0]} / {A[1]} / {A[2]} | {end:.0f} | {end - cut:.0f} | {B[0]} / {B[1]} / {B[2]} |")
    out = []; cur = None
    for s in range(int(cut), int(end) + 1):
        x = set(al[s]) if s < len(al) else set()
        if x: cur = cur or [s, set()]; cur[1] |= x
        elif cur: out.append(f"{cur[0]}-{s} " + ' '.join(f'{e}x{k}' for e, k in collections.Counter(F[g][3] for g in cur[1]).items())); wh.update({' + '.join(sorted({str(F[g][3]) for g in cur[1]})): s - cur[0]}); cur = None
    txt.append(f'{sfx}: ' + '; '.join(out))
if not T: sys.exit("no party cleared route pull 12 and reached the boss")
m = [st.median(x) for x in zip(*T)]
print(f"| median | {m[0]:.0f} | {m[1]:.0f} / {m[2]:.0f} / {m[3]:.0f} | {m[4]:.0f} | {m[5]:.0f} | {m[6]:.0f} / {m[7]:.0f} / {m[8]:.0f} |"); print('\n'.join(txt))
