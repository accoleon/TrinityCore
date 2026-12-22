"""run7rows.py DB RUN: the rows the branches of merge round E ask of the party run, per party and in all. Seconds from each party's key start."""
import sys, json, math, collections as C, statistics as st
from common import *
db, R = sys.argv[1], int(sys.argv[2])
c = connect = __import__('sqlite3').connect(f"file:{db}?mode=ro", uri=True)
ENC = ('Hoard', 'Sentinel', 'Nalorakk'); PULV = 1240280; RAID = {97462: 'RC', 98008: 'SL', 108280: 'HT'}; CAST = ('rotation.cast_verified', 'rotation.cast_unverified', 'cooldown.cast')
BOSS = {e for e, in c.execute("select distinct t.entry from encounter_target t join encounter e on e.id=t.encounter where e.run_id=? and t.name in ('The Hoardmonger','Sentinel of Winter','Nalorakk')", (R,))}
TOT = C.Counter(); HELD = []; PAIRS = []; JOIN = []
print('boss entries', sorted(BOSS))
for P in parties():
    s, M, end = P['s'], P['M'], P['end']
    E = [(t, g, k, J(p), x, y) for t, g, k, p, x, y in P['ev']]
    who = {v: g for g, v in M.items()}; tank = who['Brew']
    encs = [(n, a, z) for n, a, z, res, i in P['enc']]
    inboss = lambda t: any(a <= t <= z for n, a, z in encs)
    print(f"== {s} +{P['lv']} end {end:.0f}")
    # jail waits (i1903hz)
    chain = C.OrderedDict()
    for t, g, k, d, x, y in E:
        if k == 'pull.chain' and d.get('result') in ('jail_wait', 'jail_go', 'jail_leave'): chain.setdefault((d['chain'], int(t // 200)), []).append((t, d))
    for (ch, _), v in chain.items():
        h = max(d['held_ms'] for t, d in v) / 1000; left = [d.get('name') for t, d in v if d['result'] == 'jail_leave']
        TOT['jail chains'] += 1; TOT['jail held s'] += h; TOT['jail legs left'] += len(left); TOT['jail chains with a hazard wait'] += any(d.get('why') == 'hazard' for t, d in v)
        print(f"  jail chain {ch} from {v[0][0]:.0f} s: held {h:.1f} s, why {sorted({d.get('why') for t, d in v})}, legs left {left}")
    for t, g, k, d, x, y in E:
        if d.get('result') == 'refused' and d.get('why') == 'jailer': TOT['leftover refused jailer'] += 1; print(f"  {t:.0f} {k} refused jailer {d}")
    # Pulverize: the creature that casts it, its fights, the tank
    src = {d.get('source_guid') for t, g, k, d, x, y in E if k == 'damage.taken' and d.get('spell') == PULV}
    ent = {d.get('source_entry') for t, g, k, d, x, y in E if k == 'damage.taken' and d.get('spell') == PULV}
    fights = {d.get('source_guid') for t, g, k, d, x, y in E if k == 'damage.taken' and d.get('source_entry') in (ent or {0})}
    deaths = [(t, M[g]) for t, g, k, d, x, y in E if k == 'death.died']
    pu = [(t, M[g]) for t, g, k, d, x, y in E if k == 'damage.taken' and d.get('spell') == PULV]
    TOT['pulverize hits'] += len(pu); TOT['pulverize on tank'] += sum(m == 'Brew' for t, m in pu)
    td = sum(any(mm == 'Brew' and t <= tt <= t + 8 for tt, mm in deaths) for t, m in pu if m == 'Brew'); TOT['tank dead within 8 s of pulverize'] += td
    if pu: print(f"  Pulverize {len(pu)} hits, on the tank {sum(m == 'Brew' for t, m in pu)}, tank dead within 8 s {td}")
    # held cooldown / reserve (i1903ie Overwhelmed): group cooldown casts outside an encounter closer than 45 s
    cd = []
    for t, g, k, d, x, y in E:
        if k in CAST and d.get('spell') in RAID and not (cd and any(d['spell'] == sp and t - a < 3 for a, sp in cd[-4:])): cd.append((t, d['spell']))
    out = [(t, sp) for t, sp in cd if not inboss(t)]
    for (a, s1), (b, s2) in zip(out, out[1:]):
        if b - a >= 45: continue
        mx = {}; lost = C.Counter()
        for t, g, k, d, x, y in E:
            if k == 'damage.taken' and b - 5 <= t <= b and d.get('max_hp'): lost[g] += (d.get('health_removed', d.get('damage', 0))) / d['max_hp']; mx[g] = min(mx.get(g, 1), d['hp'] / d['max_hp'])
        L = 100 * sum(lost.values()); low = 100 * min(mx.values(), default=1)
        PAIRS.append((s, b, b - a, L, low)); print(f"  second group cooldown {RAID[s2]} at {b:.0f}, {b - a:.0f} s after {RAID[s1]}: party lost {L:.0f} % of a member in 5 s, lowest {low:.0f} %")
    TOT['group cooldowns outside encounters'] += len(out)
    # wait point (i1903ie)
    for t, g, k, d, x, y in E:
        if k == 'pull.chain' and d.get('result') == 'stand' and 'wait_x' in d:
            dd = math.dist((d['x'], d['y']), (d['wait_x'], d['wait_y'])); TOT['stands'] += 1; TOT['stands, wait point over 12 yd from the tank'] += dd > 12
    # tank_pack at bosses, Fortifying Brew (i1903ig)
    for t, g, k, d, x, y in E:
        if k == 'target.tank_pack':
            TOT['tank_pack rows'] += 1
            if d.get('from_entry') in BOSS or d.get('to_entry') in BOSS: TOT['tank_pack from or to a boss'] += 1; print(f"  {t:.0f} tank_pack boss {d}")
    fb = []
    for t, g, k, d, x, y in E:
        if k in CAST and g == tank and d.get('spell') == 115203 and not (fb and t - fb[-1] < 3): fb.append(t)
    for n, a, z in encs:
        hits = [(t, d) for t, g, k, d, x, y in E if g == tank and k == 'damage.taken' and a <= t <= min(z, end) and d.get('source_entry') in BOSS and d.get('kind') == 'spell']
        for f in [f for f in fb if a <= f <= z]:
            near = max((d.get('original', d['damage']) / d['max_hp'] for t, d in hits if f - 1 <= t <= f + 3), default=0)
            later = max((d.get('original', d['damage']) / d['max_hp'] for t, d in hits if f + 15 < t <= f + 60), default=0)
            small = near < 0.25 and later > max(near, 0.25)
            TOT['fortifying brew in an encounter'] += 1; TOT['fortifying brew on a small spell before a larger hit'] += small
            print(f"  Fortifying Brew {n} at {f - a:.0f} s: largest boss spell in -1..+3 s {100 * near:.0f} % of max, in +15..+60 s {100 * later:.0f} %{' SMALL-FIRST' if small else ''}")
    # joiners' chances against who came (i1903ii)
    dec = [(t, d) for t, g, k, d, x, y in E if k == 'pull.capacity' and d.get('result') == 'decide']
    dec = [v for i, v in enumerate(dec) if i + 1 == len(dec) or dec[i + 1][0] - v[0] > 3]
    eng = [(t, d) for t, g, k, d, x, y in E if k == 'pull.engaged']
    for i, (t, d) in enumerate(dec):
        nxt = dec[i + 1][0] if i + 1 < len(dec) else end
        o = next((a for a, gg, k, dd, x, y in E if a > t and k == 'pull.capacity' and dd.get('result') == 'outcome' and dd.get('seq') == d.get('seq')), nxt); z = min(o, nxt, end)
        inpack = [e for a, e in eng if t <= a <= z]
        if not inpack: continue
        came = {e.get('spawn_id') for e in inpack}; later_ = {e.get('spawn_id') for a, e in eng if t <= a < nxt}
        named = {int(p.split(':')[0]): (int(p.split(':')[1]), int(p.split(':')[3])) for p in (d.get('patrols') or '').split(',') if p.count(':') == 3}
        for sp, (ent_, pct) in named.items(): JOIN.append((s, i == 0, ent_, pct, sp in came, sp in later_))
        un = [(e.get('spawn_id'), e.get('entry')) for e in [e for a, e in eng if t <= a < nxt] if not e.get('in_pack') and e.get('entry') != 245567 and e.get('spawn_id') not in named]
        TOT['gathers read'] += 1; TOT['unplanned creatures'] += len(set(un))
        for sp, e_ in set(un): TOT[f'unplanned entry {e_}'] += 1
    # ground_wait -> ground_clear -> used (i1903ib)
    bo = [(t, d['result']) for t, g, k, d, x, y in E if k == 'boon.use' and d.get('result') in ('ground_wait', 'ground_clear', 'used')]
    for i, (t, res) in enumerate(bo):
        if res != 'ground_wait': continue
        nxt = [r for a, r in bo[i + 1:] if a <= t + 60]; TOT['ground_wait'] += 1; TOT['ground_wait then ground_clear'] += 'ground_clear' in nxt; TOT['ground_wait then used'] += 'used' in nxt
        print(f"  ground_wait {t:.0f}: then {nxt[:3]}")
    # deaths
    TOT['deaths'] += len(deaths)
print('\n## totals')
for k, v in sorted(TOT.items()): print(f'{k}: {v:.0f}')
print(f"second group cooldowns under 45 s: {len(PAIRS)}, of them with 300 % lost and a member at 40 % or less: {sum(p[3] >= 300 and p[4] <= 40 for p in PAIRS)}")
print('\n## joiners: chance counted against came (creature entry, first/later gather: n, sum of chances, came before the outcome, came before the next choice)')
for key in sorted({(j[2], j[1]) for j in JOIN}):
    v = [j for j in JOIN if (j[2], j[1]) == key]
    print(f"{key[0]} {'first' if key[1] else 'later'}: {len(v)}, {sum(j[3] for j in v) / 100:.1f}, {sum(j[4] for j in v)}, {sum(j[5] for j in v)}")
if JOIN: print(f"all: {len(JOIN)}, {sum(j[3] for j in JOIN) / 100:.1f}, {sum(j[4] for j in JOIN)}, {sum(j[5] for j in JOIN)}")
