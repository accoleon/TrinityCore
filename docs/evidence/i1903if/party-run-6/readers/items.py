"""items.py DB RUN OUT.pkl: per party the first gather, every gather's area damage, and the checklist rows of i1903hi/hj/hh/hl/hn/hr/hs."""
import sys, pickle, collections as C, math, bisect
from lib import *
from stats import spec_stats
db, R, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
TRASH = {241808, 241809, 241813, 241814, 241816, 245752, 245855, 245567}
CAST = ('rotation.cast_verified', 'rotation.cast_unverified')
GCD = {108280: 'HT', 98008: 'SL', 114052: 'Asc', 97462: 'RC'}
RES = {}
for P in parties(db, R):
    s, M, end = P['s'], P['M'], P['end']; o = RES[s] = dict(lv=P['lv'], end=end)
    E = [(t, g, k, J(p), x, y) for t, g, k, p, x, y in P['ev']]
    T = [e[0] for e in E]
    W = lambda a, b: E[bisect.bisect_left(T, a):bisect.bisect_right(T, b)]
    who = {v: g for g, v in M.items()}; tank = who['Brew']
    deaths = [(t, M[g]) for t, g, k, d, x, y in E if k == 'death.died']
    chain = [(t, g, d) for t, g, k, d, x, y in E if k == 'pull.chain']
    begins = [(t, d) for t, g, d in chain if d['result'] == 'begin']
    stands = []
    for t, g, d in chain:
        if d['result'] == 'stand' and (not stands or t - stands[-1][0] > 30): stands.append((t, d))
    o['stands'] = [round(t, 1) for t, d in stands]
    casts = [(t - (d.get('read_ms') or 0) / 1000, M[g], d['spell'], g) for t, g, k, d, x, y in E if k in CAST]
    dmg = [(t, M[g], d.get('target_guid'), d['amount'], d['spell'], d.get('target_entry'), d.get('kind')) for t, g, k, d, x, y in E if k == 'damage.done']
    taken = [(t, g, d) for t, g, k, d, x, y in E if k == 'damage.taken']
    def state(t):
        hp = {}
        for tt, g, d in taken:
            if tt > t: break
            if d.get('max_hp'): hp[g] = 100 * d['hp'] / d['max_hp']
        lost = sum(100 * d['health_removed'] / d['max_hp'] for tt, g, d in taken if t - 5 <= tt <= t and d.get('max_hp'))
        low = min([v for g, v in hp.items() if g != tank] or [100])
        return lost, low, sum(v <= 40 for v in hp.values())
    G = []
    for i, (t, d) in enumerate(stands):
        stop = min([end, t + 40] + [w for w in P['wipes'] if w > t])
        D = [(tt - t, m, g, a) for tt, m, g, a, sp, e, kind in dmg if t <= tt < stop and e in TRASH]
        if stop - t < 15: continue
        dead = [m for tt, m in deaths if t <= tt <= t + 40]
        G.append(dict(i=i, t=t, fighting=d.get('fighting'), secs=stop - t, st=spec_stats(D, stop - t), dead=dead))
    o['G'] = G
    # first gather
    if stands:
        t = stands[0][0]
        o['begin'] = begins[0][0] if begins else None; o['stand'] = t
        o['together'] = next((tt - t for tt, g, k, d, x, y in E if k == 'pull.stand_pack' and tt >= t and d.get('fighting') and d['near'] >= .9 * d['fighting']), None)
        first_hit = next((tt for tt, g, d in taken if d.get('source_entry') in TRASH), None); o['first_hit'] = first_hit
        o['dead_60'] = [m for tt, m in deaths if tt <= t + 60]
    d = next((d for tt, g, k, d, x, y in E if k == 'pull.capacity' and d.get('result') == 'decide'), None)
    if d: o['decide'] = {k: d.get(k) for k in ('chosen', 'beside', 'ceiling', 'gather_max', 'reason', 'candidates')}
    # group cooldowns
    cds = [(tt, sp, g) for tt, m, sp, g in casts if sp in GCD]
    o['cds'] = []
    for i, (t, d) in enumerate(stands[:3]):
        nxt = stands[i + 1][0] if i + 1 < len(stands) else end
        rows = [(round(tt - t, 1), GCD[sp], *map(round, state(tt - .1))) for tt, sp, g in cds if t - 20 <= tt < min(t + 75, nxt)]
        dd = [(round(tt - t, 1), m) for tt, m in deaths if t <= tt < min(t + 75, nxt)]
        bad = []
        for tt, m in deaths:
            if t <= tt < min(t + 75, nxt):
                ready = [n for n, sp in (('HT', 108280), ('SL', 98008)) if not any(sp == q and tt - 150 < u < tt for u, q, g in cds)]
                lost = state(tt - .1)[0]
                if ready and lost >= 150: bad.append((round(tt - t), m, ready, round(lost)))
        o['cds'].append(dict(t=round(t, 1), rows=rows, dead=dd, dead_ready=bad,
            ready60=[n for n, sp in (('HT', 108280), ('SL', 98008)) if not any(sp == q and t - 150 < u <= t + 60 for u, q, g in cds)], seen60=end >= t + 60))
    # hi: Feral
    feral = who['Feral']
    o['open_refused'] = dict(C.Counter(f"{d.get('role')}:{d.get('spell')}" for tt, g, k, d, x, y in E if k == 'pull.open_refused'))
    o['open_refused_g1'] = dict(C.Counter(d.get('spell') for tt, g, k, d, x, y in E if k == 'pull.open_refused' and stands and tt <= stands[0][0] + 40))
    o['area_hit'] = [(round(tt), d.get('role'), d.get('spell'), d.get('target')) for tt, g, k, d, x, y in E if k == 'pull.area_hit']
    fd = [(tt, sp, g, kind) for tt, m, g, a, sp, e, kind in dmg if m == 'Feral']
    ft = [x[0] for x in fd]
    def hit(t, spells):
        return len({g for tt, sp, g, kind in fd[bisect.bisect_left(ft, t - .1):bisect.bisect_right(ft, t + .75)] if sp in spells and kind != 'periodic'})
    rk = [hit(tt, {1822}) for tt, m, sp, g in casts if m == 'Feral' and sp == 1822]
    sw = [hit(tt, {106785}) for tt, m, sp, g in casts if m == 'Feral' and sp == 106785]
    o['rake'] = (sum(x >= 2 for x in rk), len(rk)); o['swipe0'] = (sum(x == 0 for x in sw), len(sw))
    # hj: Arms
    o['bladestorm_g1'] = [round(tt - stands[0][0], 1) for tt, m, sp, g in casts if sp == 446035 and stands and -15 <= tt - stands[0][0] < 40]
    ups = [tt for tt, g, k, d, x, y in E if k == 'metrics.aura' and d.get('spell') == 1269391 and d.get('what') == 'apply' and M[g] == 'Arms']
    boss = []
    for nm, a, z, res, i in P['enc']:
        if 'Hoard' not in nm: continue
        z = min(z, end); dur = z - a
        ad = sum(x[3] for x in dmg if x[1] == 'Arms' and a <= x[0] <= z and x[5] == 241812) / dur / 1e3
        n = lambda sp: sum(1 for tt, m, q, g in casts if m == 'Arms' and q == sp and a <= tt <= z)
        bel = []
        for tt, g, d in taken:
            if d['spell'] in (1234681, 1235125) and a <= tt <= z and (not bel or tt - bel[-1][0] > 15): bel.append((tt, d['spell']))
        tot = []
        for tt, sp in bel[1:]:
            tot.append(sum(1 for u, m, q, g in casts if m == 'Resto' and q in (5394, 157153, 1267068) and -1.2 <= u - tt <= 2))
        own = []
        for j, (tt, sp) in enumerate(bel):
            if j < 5: continue
            fired = {M[g] for u, g, k, d, x, y in W(tt - 8, tt + 4) if k == 'controller.order' and d.get('kind') == 'defensive' and d.get('state') == 'fired'}
            raid = [GCD[q] for u, q, g in cds if tt - 8 <= u <= tt + 4]
            alive = [m for m in M.values() if not any(m2 == m and a <= u < tt for u, m2 in deaths)]
            own.append((j + 1, len(fired), len(alive), raid))
        bs = [d for tt, g, d in taken if d['spell'] == 1235129 and a <= tt <= z]
        bsh = C.Counter(M[g] for tt, g, d in taken if d['spell'] == 1235129 and a <= tt <= z)
        boss.append(dict(a=round(a), res=res, dur=round(dur), arms_kdps=round(ad), upg_min=round(60 * sum(a <= u <= z for u in ups) / dur, 2), heroic_min=round(60 * n(1269383) / dur, 1),
            ms_min=round(60 * n(12294) / dur, 1), totem_in=sum(tot), bellows=len(bel), own67=own, bonespike=dict(bsh)))
    o['boss'] = boss
    # hl
    used = [(tt, g, d) for tt, g, k, d, x, y in E if k == 'gate.use' and d.get('result') == 'used']
    done = next((tt for tt, g, k, d, x, y in E if k == 'gate.done'), None)
    o['gate'] = dict(first=(round(used[0][0], 1), used[0][2].get('use_entry')) if used else None, done=done and round(done), turned=[(round(tt), M[g]) for tt, g, k, d, x, y in E if k == 'gate.turned_back'],
        bush244941=next((round(tt, 1) for tt, g, d in used if d.get('use_entry') == 244941), None), e245750=any(d.get('use_entry') == 245750 and stands and tt <= stands[0][0] for tt, g, d in used),
        errands_pre=[(round(tt, 1), M[g], d['use_entry'], round(d['detour_yd'])) for tt, g, k, d, x, y in E if k == 'gate.errand' and stands and tt < stands[0][0]])
    sk = next((tt for tt, m, g, a, sp, e, kind in dmg if e == 245855 and False), None)
    k_ = next((tt for tt, g, k, d, x, y in E if k == 'damage.done' and d.get('target_entry') == 245855 and d.get('killed')), None)
    o['spirit_dead'] = k_ and round(k_, 1)
    feast = {}
    for tt, g, k, d, x, y in E:
        if k == 'timeline.enemy_cast' and 'Feast of Misery' in str(d.get('spell_name')): feast.setdefault((d.get('caster_guid'), round(tt / 3)), round(tt))
    o['feasts_to_stand40'] = sorted(set(v for v in feast.values() if stands and v <= stands[0][0] + 40))
    # hn
    hop = next((round(tt, 1) for tt, g, k, d, x, y in E if k == 'navlink.cross' and d.get('result') == 'hop' and g == tank and tt >= -1), None)
    o['hop'] = hop
    big = []
    for tt, d in begins:
        if d.get('pack', 0) < 9: continue
        rows = [(u, g, q) for u, g, q in chain if tt <= u <= tt + 45 and q.get('chain') == d.get('chain')]
        plan = next((q for u, g, q in rows if q['result'] == 'stand_plan'), {})
        tagger = plan.get('tagger', '')
        tm = next((M[g] for g in M if P['n'][g] == tagger), None)
        big.append(dict(t=round(tt), pack=d['pack'], tags=plan.get('tags'), tagger=tm, casts=[round(u - tt, 1) for u, g, q in rows if q['result'] == 'tag_cast'],
            res=dict(C.Counter(q['result'] for u, g, q in rows if q['result'].startswith('tag'))), tagger_died=any(m == tm and tt <= u <= tt + 30 for u, m in deaths)))
    o['big'] = big
    w = lambda r: next((u for u, g, q in chain if q['result'] == r), None)
    rg, st_ = w('regroup'), w('stand')
    if rg and st_:
        pos = [(u, x, y) for u, g, k, d, x, y in E if g == tank and x and rg <= u <= rg + 5]
        yd = sum(math.dist(a[1:], b[1:]) for a, b in zip(pos, pos[1:])); sec = pos[-1][0] - pos[0][0] if len(pos) > 1 else 0
        o['walkback'] = dict(speed=round(yd / sec, 1) if sec else None, secs=round(st_ - rg, 1), lust=[round(u - rg, 1) for u, m, sp, g in casts if sp == 116841 and rg - 1 <= u <= st_ + 1] +
            [round(u - rg, 1) for u, g, k, d, x, y in E if k == 'encounter.move_ability' and d.get('spell') == 116841 and d.get('result') == 'ok' and rg - 1 <= u <= st_ + 1])
    o['begin_repeat'] = sum(b[0] - a[0] < 1 for a, b in zip(begins, begins[1:]))
    o['way'] = dict(C.Counter(d['result'] for tt, g, k, d, x, y in E if k == 'way.round'))
    o['called'] = [(round(tt), d['result']) for tt, g, k, d, x, y in E if k == 'gate.called']
pickle.dump(RES, open(out, 'wb'))
