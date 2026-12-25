"""The acceptance table: check.py DB RUN LOGPKLDIR. Places at the landing, tombs struck by one area cast while 4 or 5 stand, tombs standing as Pulverize lands, its hits.
The log's area casts are those of its keys at +20, as in the task's own table; ours are grouped in half seconds the same way."""
import sys, math, bisect, pickle, sqlite3, collections as C, statistics as S
db, run, A = sys.argv[1], int(sys.argv[2]), sys.argv[3]
d = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
WANT = ['Black Powder', 'Shuriken Storm', 'Bladestorm', 'Cleave', 'Thrash']
nm = {}
for m in pickle.load(open(A + '/mw.pkl', 'rb')):
    for c in m[6]: nm[c[2]] = c[1]
for k in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nt-ridge/work/casts.pkl', 'rb')).values(): nm.update(k['ab'])
def struck(sets):
    n = C.defaultdict(list)
    for hits in sets:
        first, last, by = {}, {}, C.defaultdict(set)
        for t, g, s, tb in hits: first[tb] = min(first.get(tb, 9e9), t); last[tb] = max(last.get(tb, 0), t); by[g, s, round(t * 2)].add(tb)
        for (g, s, q), v in by.items():
            if sum(first[x] - .6 <= q / 2 <= last[x] + .3 for x in first) >= 4: n[s].append(len(v))
    return n
L = pickle.load(open(A + '/tombdmg.pkl', 'rb')); lg = struck([[(e[0], e[1], e[2], e[3]) for e in k['ev']] for k in L.values() if k['level'] == 20])
K = d.execute('select id,instance_id from keystone_run where run_id=? order by 2', (run,)).fetchall()
mid, wid, near, W8 = [], [], [], 0; sets = []; stand = C.Counter(); hitrows = []; strikes = 0; life = []; per = C.defaultdict(list)
for ki, inst in K:
    M = {g: (n, ro) for g, n, ro in d.execute('select guid,name,role from keystone_member where keystone_run=?', (ki,))}
    route = d.execute('select route from keystone_run where id=?', (ki,)).fetchone()[0]
    P = {g: d.execute('select t,x/100.0,y/100.0 from member_sample where run_id=? and instance_id=? and guid=? order by t', (run, inst, g)).fetchall() for g in M}; T = {g: [x[0] for x in v] for g, v in P.items()}
    tomb = d.execute('select c.unit,c.begin_ms,c.end_ms from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=246591 order by 2', (run, inst)).fetchall()
    life += [(e - b) / 1000 for u, b, e in tomb if e]; w0 = []
    for u, b, e in tomb:
        if not w0 or b - w0[-1] > 6000: w0.append(b)
    for w in w0:
        at = [P[g][min(len(P[g]) - 1, bisect.bisect_left(T[g], w))][1:] for g in M if P[g]]; q = [math.dist(a, b) for i, a in enumerate(at) for b in at[:i]]
        if len(q) == 10: mid.append(S.median(q)); wid.append(max(q)); near.append(sum(x <= 8 for x in q) / 10); per[route].append((S.median(q), max(q)))
    U = [t[0] for t in tomb]
    if U: sets.append([(t / 1000, g, nm.get(s, str(s)), u) for t, g, s, u in d.execute(f"select t,guid,spell,target from damage_done where run_id=? and instance_id=? and target in ({','.join(map(str, U))})", (run, inst)) if g in M])
    P0 = sorted({t for t, in d.execute("select t from event_row where run_id=? and json_extract(payload,'$.instance_id')=? and type='enemy_cast_begin' and json_extract(payload,'$.spell')=1240280", (run, inst))})
    for t in P0:
        # a cast that ran to its end: the Avatar still fights 4 s later
        end = t + 4000
        alive = d.execute('select count(*) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=241869 and begin_ms<=? and (end_ms is null or end_ms>?)', (run, inst, t, end)).fetchone()[0]
        if alive: strikes += 1; stand[sum(b < end - 100 < (e or 9e15) for u, b, e in tomb)] += 1
    st = d.execute('select started_ms from keystone_run where id=?', (ki,)).fetchone()[0]
    for t, g in d.execute('select t,guid from damage_taken where run_id=? and instance_id=? and spell=1240280', (run, inst)):
        if g in M: hitrows.append((inst, round((t - st) / 1000, 1), *M[g]))
ou = struck(sets)
print(f'keys {len(K)} waves {len(mid)}: two members apart, median {S.median(mid):.1f} (<= 6.5) | widest pair {S.median(wid):.1f} (<= 11) | pairs within 8 yd {S.mean(near):.0%} | tomb life deciles', [round(x, 1) for x in S.quantiles(life, n=10)])
for r, v in sorted(per.items()): print(f'   {r:13s} waves {len(v):3d} median {S.median(x[0] for x in v):.1f} widest {S.median(x[1] for x in v):.1f}')
for s in WANT:
    a, b = lg[s], ou[s]; print(f'   {s:15s} log {S.mean(a):.1f} (n{len(a)}) ours {S.mean(b) if b else 0:.1f} (n{len(b)}) = {S.mean(b) / S.mean(a) if b else 0:.2f} (>= 0.9)')
print('Pulverize casts', strikes, 'tombs standing as one lands', sorted(stand.items())); o = [h for h in hitrows if h[3] != 'tank']
print('Pulverize hits off the tank', len(o), '(<= 2)', o, '| on the tank', len(hitrows) - len(o))
