"""spans.py: the seconds of the eight keys of the set `no` between two gathers: no creature struck or striking for 3 s and more (idle), or at most two (thin), between the keystone's start and its last fight, outside boss fights.
An idle span in which `lead.regroup` holds the party goes to that hold whole (phases.py has the seconds the hold really took). Any other second goes to the reason of the last `Group.pull.leftover` row before it (a refusal's reason; else its result) and, with no row since the last fight began, to the running row of the order that holds the party. The fight that followed a span: the least health of the tank and of another member and the deaths in the 40 s after its end."""
import facts as X, collections as C, json, sqlite3
c = sqlite3.connect(f'file:{X.B.W}/raw/no.sqlite?mode=ro', uri=True); nm = dict(c.execute('select name,guid from bot')); st = {}; who = {}; left = C.defaultdict(list); lv = {}
for t, ty, p in c.execute("select t,type,payload from event where run_id=3 and subsystem='Group' and ((feature='pull' and type in ('capacity','leftover')) or (feature='run' and type='keystone')) order by t"):
    p = json.loads(p); g = p.get('group')
    if p.get('result') == 'running': st.setdefault(g, t)
    if ty == 'capacity' and p['result'] == 'decide': who.setdefault(g, {m.split(':')[0]: m.split(':')[1] for m in p['members'].split()}); lv[g] = p['key_level'], p['instance_id']
    if ty == 'leftover': left[g].append((t, sorted({w.split(':')[-1] for w in p['why'].split(',')})[0] if p['result'] == 'refused' and p.get('why') else p['result']))
hold = C.defaultdict(list)
for t, p in c.execute("select t,payload from event where run_id=3 and subsystem='Group' and feature='lead' and type='regroup' order by t"):
    p = json.loads(p); hold[p.get('group')].append((t, p.get('result'), p.get('straggler'), p.get('straggler_yd') or 0, p.get('hold')))
boss = [tuple(x) for x in c.execute('select instance_id,opened_ms,coalesce(ended_ms,opened_ms+300000) from encounter where run_id=3')]
I = C.defaultdict(C.Counter); Th = C.defaultdict(C.Counter); rows = []
for g, m in sorted(who.items()):
    ids = {nm[x]: r for x, r in m.items() if x in nm}; q = ','.join(map(str, ids)); hits = []; hp = []
    for t, gu, ty, p in c.execute(f"select t,guid,type,payload from event where guid in ({q}) and t>=? and subsystem='Combat' and feature='damage' and type in ('taken','done') order by t", (st[g],)):
        p = json.loads(p); u = p.get('target_guid') if ty == 'done' else p.get('source_guid')
        if ty == 'taken': hp.append((t, 't' if ids[gu] == 't' else 'o', p['hp'] / max(1, p['max_hp'])))
        if u and u.startswith(('Creature', 'Vehicle')): hits.append((t, u))
    dead = [x[0] for x in c.execute(f"select t from event where guid in ({q}) and feature='death' and type='died'")]; n = int((max(b for i, a, b in boss if i == lv[g][1]) - st[g]) // 1000); life = {}
    for t, u in hits:
        if t > st[g] + n * 1000: break
        s = (t - st[g]) / 1000; a = life.setdefault(u, []); a.append(s)
    alive = [0] * (n + 2)
    for u, a in life.items():
        i = 0
        for s, e in zip(a, a[1:] + [1e9]):     # a creature fights until 5 s without a blow
            if e - a[i] > 0 and e - s > 5:
                for k in range(int(a[i]), min(n, int(s)) + 1): alive[k] += 1
                i = a.index(e) if e < 1e9 else i
    B = [((a - st[g]) / 1000, (b - st[g]) / 1000) for i, a, b in boss if i == lv[g][1]]; key = f'+{lv[g][0]} {g[-1]}'; k = 0; first = next(i for i, x in enumerate(alive) if x)
    why = lambda s: next((w for t, w in reversed(left[g]) if t <= st[g] + s * 1000), 'none yet')
    while k <= n:
        z = k
        while z <= n and alive[z] == 0 and not any(a <= z <= b for a, b in B): z += 1
        if z - k >= 3 and k > first and z <= n:
            w = why(k); R = [x for x in hold[g] if st[g] + k * 1000 - 500 <= x[0] <= st[g] + z * 1000 and x[1] in ('holding', 'gave_up', 'strung_out')]
            far = max((x[3] for x in R), default=0)
            if R: w = f"a hold for a member {'over 100' if far > 100 else '40 to 100' if far > 40 else 'under 40'} yd behind"
            I[w][key] += z - k; e = st[g] + z * 1000; h = [x for x in hp if e <= x[0] <= e + 40000]; rows.append((key, k, z - k, w, min([x[2] for x in h if x[1] == 't'] or [1]), min([x[2] for x in h if x[1] == 'o'] or [1]), sum(e <= d <= e + 40000 for d in dead)))
        if z == k and 0 < alive[k] <= 2 and not any(a <= k <= b for a, b in B): Th[why(k)][key] += 1
        k = max(z, k + 1)
K = sorted({r[0] for r in rows})
for name, T in (('idle seconds (nobody fights), by the last reason', I), ('thin seconds (one or two creatures), by the last reason', Th)):
    print(name, '|', ' | '.join(K), '| sum')
    for w, v in sorted(T.items(), key=lambda z: -sum(z[1].values())): print(w, '|', ' | '.join(str(v[x]) for x in K), '|', sum(v.values()))
    print('all |', ' | '.join(str(sum(v[x] for v in T.values())) for x in K), '|', sum(sum(v.values()) for v in T.values()), '\n')
print('idle spans of 6 s and more: key | from s | seconds | reason | least health in the 40 s after: tank, others | deaths')
for r in rows:
    if r[2] >= 6: print('%s | %d | %d | %s | %.0f%% %.0f%% | %d' % (*r[:4], r[4] * 100, r[5] * 100, r[6]))
