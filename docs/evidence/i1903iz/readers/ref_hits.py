"""ref_hits.py [DB:RUN:LABEL ...]: Chain Heal against Healing Wave of the reference Restoration Shamans (Warcraft Logs response cache) and of our pulls of The Hoardmonger: the 6 s before and after each party-wide hit
(one enemy ability takes 20 percent of the maximum health or more, absorbed part counted, from three members within 0.7 s), and every cast by the number of members at 85 percent or less and by mana.
Health and mana are read at the start of the cast (1.5 s before it lands). Run with uv run -q --with 'click>=8.5,<9' --with rich --with zstandard python."""
import sys, json, sqlite3, bisect, collections as C, statistics as st, importlib.machinery, importlib.util
ROOT = '/home/accoleon/wowmidnight'
_l = importlib.machinery.SourceFileLoader('mpc', ROOT + '/tools/mplus-compare/mplus-compare'); mpc = importlib.util.module_from_spec(importlib.util.spec_from_loader('mpc', _l)); sys.modules['mpc'] = mpc; _l.exec_module(mpc)
N = {1064: 'CH', 77472: 'HW', 61295: 'RT', 73685: 'UL', 8004: 'HS'}; med = lambda v: st.median(v) if v else float('nan')
def near(h, t):
    i = bisect.bisect_right(h, (t, 9e9)) - 1; return h[i][1] if i >= 0 else 100.
def hits(rows):   # (t, spell, member, share of maximum health)
    G = []; last = {}
    for t, s, m, x in sorted(rows):
        if x < .2: continue
        g = last.get(s)
        if g and t - g[0] < .7: g[2].add(m)
        else: g = last[s] = [t, s, {m}]; G.append(g)
    out = []
    for t, s, m in sorted(G, key=lambda g: g[0]):
        if len(m) >= 3 and (not out or t - out[-1][0] > 6): out.append((t, s))
    return out
def ref(sel, windows):
    r = mpc.resolve_ref(sel, mpc.WclCache(mpc.runtime_root() / 'cache' / 'warcraftlogs')); pl = r.players(); h = next(a for a in pl if pl[a]['spec'] == 'Shaman-Restoration'); tank = next(a for a in pl if pl[a]['role'] == 'tank')
    P = r.positions(); hp = {x: [(q[0], 100 * q[4] / q[5]) for q in P.get(f'{x}.0', []) if q[5]] for x in pl}; mx = {x: med([q[5] for q in P.get(f'{x}.0', []) if q[5]]) for x in pl}; out = dict(name=r.label, h=h, tank=tank, hp=hp, casts=[], hits=[], sec=0)
    for a, b in windows:
        out['sec'] += b - a; rows = []
        for e in r.events('DamageTaken', 'Friendlies', a, b):
            if e['type'] == 'damage' and not e.get('tick') and e.get('targetID') in pl and e.get('abilityGameID', 1) != 1: rows.append((r.fs(e['timestamp']), e['abilityGameID'], e['targetID'], (e.get('amount', 0) + e.get('absorbed', 0)) / mx[e['targetID']]))
        out['hits'] += hits(rows)
        for t, s, tg, e in mpc.ref_player_casts(r, a, b, 100).get(h, []):
            if s in N: m = [c for c in e.get('classResources') or [] if c.get('type') == 0 and c.get('max')]; out['casts'].append((t, N[s], tg if tg in pl else h, 100 * m[0]['amount'] / m[0]['max'] if m else None))
    return out
def ours(spec):
    db, run, lab = spec.split(':'); c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); out = []; seen = set()
    for enc, inst, a, b in c.execute('select id,instance_id,opened_ms,ended_ms from encounter where encounter_id=3207 and run_id=? order by opened_ms', (run,)).fetchall():
        if inst in seen: continue
        seen.add(inst); who = dict(c.execute('select guid,name from encounter_player where encounter=?', (enc,)).fetchall()); G = {n: g for g, n in who.items()}; h = next(g for g, n in who.items() if n.startswith('Kuko')); q = ','.join(map(str, who)); d = c.execute('select min(t_ms) from encounter_death where encounter=?', (enc,)).fetchone()[0]; end = min(b, d or b)
        hp = {g: [] for g in who}; rows = []; casts = []; mana = []; last = {}
        for t, g, f, y, p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and guid in({q}) and t between ? and ? and (type='taken' or (feature='heal' and type='done') or type='cast_verified') order by t", (run, a - 5000, end)):
            x = (t - a) / 1000; j = json.loads(p)
            if y == 'taken':
                hp[g].append((x, 100 * j['hp'] / j['max_hp']))
                if j['kind'] == 'spell' and x > 0: rows.append((x, j['spell'], g, (j['damage'] + j['absorbed']) / j['max_hp']))
            elif y == 'done':
                k = G.get(j['target'])
                if k is None or not j['target_max_hp']: continue
                hp[k].append((x, j['target_hp_pct']))
                if g == h and x > 0 and j['spell'] in N and not j['periodic'] and not j.get('source') and x - last.get(j['spell'], -9) > .5: casts.append((x, N[j['spell']], k)); last[j['spell']] = x
            elif g == h and j.get('power_before', 0) > 0: mana.append((x, j['power_before'] / 2760.))
        out.append(dict(name=lab, h=h, tank=next(g for g, n in who.items() if n.startswith('Viad')), hp=hp, hits=hits(rows), sec=(end - a) / 1000, casts=[(x, s, k, near(mana, x - .02) if mana else None) for x, s, k in casts]))
    return out
def table(name, L):
    sec = sum(r['sec'] for r in L); nh = sum(len(r['hits']) for r in L); print(f"\n== {name}: {sec:.0f} s, {nh} party-wide hits {dict(C.Counter(s for r in L for _, s in r['hits']).most_common(6))}")
    for lab, lo, hi in (('6 s before', -6, -.02), ('0 to 2 s after', -.02, 2), ('2 to 6 s after', 2, 6)):
        o = []
        for s in ('CH', 'HW', 'RT', 'UL'):
            v = [(near(r['hp'][k], t - (1.5 if s in ('CH', 'HW') else .1)), k == r['h'], k == r['tank']) for r in L for h, _ in r['hits'] for t, x, k, _ in r['casts'] if x == s and lo <= t - h < hi]
            o.append(f"{s} {len(v)/max(1, nh):.2f} a hit" + (f" (on itself {100*sum(x[1] for x in v)/len(v):.0f}%, tank {100*sum(x[2] for x in v)/len(v):.0f}%, health {med([x[0] for x in v]):.0f})" if v else ''))
        print(f'  {lab}: ' + ' | '.join(o))
    print(f"  healer's health at the hit: median {med([near(r['hp'][r['h']], h - .05) for r in L for h, _ in r['hits']]):.0f}, under 90: {sum(near(r['hp'][r['h']], h - .05) < 90 for r in L for h, _ in r['hits'])} of {nh}; at the hit it is lower than after it by {med([near(r['hp'][r['h']], h - .05) - near(r['hp'][r['h']], h + .3) for r in L for h, _ in r['hits']]):.0f}")
    A = [(s, sum(near(v, t - 1.5) <= 85 for v in r['hp'].values()), min(near(v, t - 1.5) for v in r['hp'].values()), near(r['hp'][r['h']], t - 1.5), m, k == r['h']) for r in L for t, s, k, m in r['casts'] if s in ('CH', 'HW')]
    f = lambda v: f"{sum(x[0] == 'CH' for x in v)}/{sum(x[0] == 'HW' for x in v)}" + (f" ({100*sum(x[0] == 'CH' for x in v)/len(v):.0f}%)" if v else '')
    print('  Chain Heal / Healing Wave (Chain Heal share), members at 85 or less: ' + ', '.join(f'{n}: {f([x for x in A if x[1] == n])}' for n in range(6)))
    print('    lowest member: ' + ', '.join(f'{a}-{b}: {f([x for x in A if a <= x[2] < b])}' for a, b in ((0, 30), (30, 50), (50, 70), (70, 85), (85, 101))) + f"; healer itself at 70 or less: {f([x for x in A if x[3] <= 70])}, of the casts then on itself: CH {sum(x[5] for x in A if x[3] <= 70 and x[0] == 'CH')}, HW {sum(x[5] for x in A if x[3] <= 70 and x[0] == 'HW')}")
    print('    mana percent: ' + ', '.join(f'{a}-{b}: {f([x for x in A if x[4] is not None and a <= x[4] < b])}' for a, b in ((0, 15), (15, 30), (30, 50), (50, 75), (75, 101))) + f'; without a mana reading {sum(x[4] is None for x in A)}')
REF = (('26582959', [(0, 900), (909, 1147), (1413, 1646)]), ('27700909', [(919, 1112), (1364, 1565)]), ('27596246', [(1034, 1289), (1610, 1865)]), ('7gZwzt2h9YMVcFTQ#4', [(0, 1831)]), ('2hWPTdbq1fjvVR6H#24', [(0, 1859)]))
if __name__ == '__main__':
    L = [ref(*x) for x in REF]
    for r in L: table(r['name'], [r])
    table('the five references', L); H = []
    for (sel, _), (a, b) in zip((REF[0], REF[3], REF[4]), ((270, 507), (270, 526), (282, 556))): H.append(ref(sel, [(a, b)]))
    table('three references, The Hoardmonger only', H)
    for s in sys.argv[1:]: table(s.split(':')[-1] + ' (ours, The Hoardmonger until the first death)', ours(s))
