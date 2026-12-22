"""run12-stretch.py DB:RUN ... : +20 parties, per stretch the seconds, party damage, in-combat seconds (damage rows merged where <= 5 s apart) and damage per in-combat second; then median non-crit hit per spell."""
import sys, json, sqlite3, statistics as st, collections as C
MEM = ("Viad", "Kuko", "Tufl", "Tret", "Saed"); NAMES = ['key start to Hoardmonger pull', 'Hoardmonger fight', 'Hoardmonger death to Sentinel pull', 'Sentinel fight', 'Sentinel death to Nalorakk pull', 'Nalorakk fight']
REF = [270.0, 237.5, 411.3, 223.9, 280.2, 223.0]
SPELLS = {0: 'melee swing (armor)', 12294: 'Mortal Strike (armor)', 7384: 'Overpower (armor)', 772: 'Rend', 262115: 'Deep Wounds (bleed)', 1079: 'Rip (bleed)', 155722: 'Rake (bleed)', 5221: 'Shred (armor)', 106785: 'Swipe (armor)', 193315: 'Sinister Strike (armor)', 2098: 'Dispatch (armor)', 121253: 'Keg Smash', 123725: 'Breath of Fire (fire)', 188389: 'Flame Shock (fire)', 51505: 'Lava Burst (fire)'}
for arg in sys.argv[1:]:
    db, R = arg.rsplit(':', 1); R = int(R); c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); n = dict(c.execute('select guid,name from bot')); K = {}
    for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
        d = json.loads(p)
        if d['result'] == 'running' and g in n: K.setdefault(n[g][-2:], (t, d['level'], d['instance_id']))
    S = C.defaultdict(list); H = C.defaultdict(list)
    for s, (t0, lv, ins) in sorted(K.items()):
        if lv != 20: continue
        q = ','.join(str(g) for g, x in n.items() if x[-2:] == s and x[:4] in MEM)
        e = {}
        for m, a, b, r in c.execute("select name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms>=? order by opened_ms", (R, ins, t0)):
            if r == 'kill': e[m] = (a, b)
        marks = [t0] + [x for m in ('The Hoardmonger', 'Sentinel of Winter', 'Nalorakk') for x in e.get(m, (None, None))]
        D = []
        for t, p in c.execute(f"select t,payload from event where run_id=? and guid in ({q}) and feature='damage' and type='done' and t>=? order by t", (R, t0)):
            d = json.loads(p)
            if d.get('target_entry'):
                D.append((t, d['amount']))
                if not d.get('crit') and d.get('spell') in SPELLS: H[d['spell']].append(d['amount'])
        for i in range(6):
            a, b = marks[i], marks[i + 1]
            if a is None or b is None: continue
            v = [x for x in D if a <= x[0] < b]; comb = 0; start = last = None
            for t, _ in v:
                if last is None or t - last > 5000:
                    if last is not None: comb += (last - start) / 1000 + 1
                    start = t
                last = t
            if last is not None: comb += (last - start) / 1000 + 1
            S[i].append(((b - a) / 1000, sum(x[1] for x in v) / 1e6, comb))
    print('==', db.split('/')[-1], 'run', R, '+20 medians over parties that reached the stretch\'s end')
    print('stretch | n | reference s | seconds | in-combat s | out of combat s | party damage M | damage per in-combat s M')
    for i in range(6):
        v = S[i]
        if not v: continue
        md = lambda f: st.median(f(x) for x in v)
        print('%s | %d | %.0f | %.0f | %.0f | %.0f | %.0f | %.3f' % (NAMES[i], len(v), REF[i], md(lambda x: x[0]), md(lambda x: x[2]), md(lambda x: x[0] - x[2]), md(lambda x: x[1]), md(lambda x: x[1] / x[2])))
    print('median non-crit hit:', '; '.join('%s %.0f (n=%d)' % (SPELLS[k], st.median(v), len(v)) for k, v in sorted(H.items())))
