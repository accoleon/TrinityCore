#!/usr/bin/env python3
"""trash_split.py SPEC DB:RUNS: trash only, by the creatures the player struck in each 5 s window (1-2, 3-4, 5-7, 8+): the share of the windows, casts a minute and damage a second
of each ability, hits a cast, median noncritical hit: reference log, the other logs of the specialization (median log), our runs (median run)."""
import sys, collections as C, statistics as S
sys.path.insert(0, __file__.rsplit('/docs/evidence', 1)[0] + '/docs/evidence/i1903mw/readers')
import abil
mpc = abil.mpc; spec, dbp = sys.argv[1:3]; BOSS = {241812, 244100, 246404}; B = ['1-2', '3-4', '5-7', '8+']
bk = lambda n: B[0] if n < 3 else B[1] if n < 5 else B[2] if n < 8 else B[3]
def side(dm, cs):
    W = C.defaultdict(set); bossw = set()
    for t, s, a, cr, tg, boss, k in dm:
        W[int(t // 5)].add(tg)
        if boss: bossw.add(int(t // 5))
    w = {k: bk(len(v)) for k, v in W.items() if k not in bossw}; n = C.Counter(w.values())
    r = {b: C.defaultdict(lambda: [0, 0, 0, []]) for b in B}
    for t, s in cs:
        b = w.get(int(t // 5))
        if b: r[b][s][0] += 1
    for t, s, a, cr, tg, boss, k in dm:
        b = w.get(int(t // 5))
        if b:
            x = r[b][s]; x[1] += a; x[2] += 1
            if not cr and not k: x[3].append(a)
    tot = max(1, sum(n.values()))
    return {b: (n[b] / tot, {s: (x[0] / n[b] * 12, x[1] / n[b] / 5000, x[2] / n[b] * 12, S.median(x[3]) / 1000 if x[3] else 0) for s, x in r[b].items()}) for b in B if n[b]}
G = {'ref': [], 'logs': [], 'ours': []}; names = {}
for rid, r, end in abil.refs():
    pl = r.players(); own = r.owner(); act, ab = r.master(); ids = [i for i, p in pl.items() if p['spec'] == spec]
    if not ids: continue
    i = ids[0]; dm = []
    for e in mpc.ref_damage_events(r, 0, end):
        src = e.get('sourceID'); o = src if src in pl else own.get(src)
        if e['type'] == 'damage' and o == i and e.get('targetID') not in pl and e.get('targetID') not in own:
            dm.append((r.fs(e['timestamp']), e['abilityGameID'] if e['abilityGameID'] != 1 else 0, e.get('amount', 0) + e.get('absorbed', 0), e.get('hitType') == 2, (e['targetID'], e.get('targetInstance', 0)), act.get(e['targetID'], {}).get('gameID') in BOSS, bool(e.get('overkill'))))
    G['ref' if rid == '26968381' else 'logs'].append(side(dm, [(t, x) for t, x, _, _ in mpc.ref_player_casts(r, 0, end).get(i, [])]))
db = mpc.Ours(dbp)
for P in db.parties():
    for g, m in P.members.items():
        if m['spec'] != spec: continue
        f = lambda t: (t - P.start) / 1000
        dm = [(f(t), d.get('spell') or 0, d.get('amount') or 0, bool(d.get('crit')), d.get('target_guid'), d['target_entry'] in BOSS, bool(d.get('killed'))) for t, _, d in db.rows([g], 'damage', 'done', P.start, P.last, P.run) if d.get('target_entry')]
        G['ours'].append(side(dm, [(f(t), x) for t, x, _, _ in mpc.dedupe_casts(mpc.our_casts(P, g, P.start, P.last, ('rotation', 'heal', 'cooldown', 'kick')))]))
import subprocess, pickle, os
try: nm = pickle.load(open('/tmp/ng_sp.pickle', 'rb'))
except Exception: nm = {}
med = lambda v: S.median(v) if v else 0
for b in B:
    row = {k: [x[b] for x in v if b in x] for k, v in G.items()}
    print(f"\n== {b} creatures: share of windows " + ' '.join(f"{k} {med([x[0] for x in v]) * 100:.0f}%" for k, v in row.items()) + ' | k/s ' + ' '.join(f"{k} {med([sum(y[1] for y in x[1].values()) for x in v]):.0f}" for k, v in row.items()))
    sp = {s for v in row.values() for x in v for s in x[1]}
    g = lambda k, s, j: med([x[1].get(s, (0, 0, 0, 0))[j] for x in row[k]])
    rk = sorted(sp, key=lambda s: g('ours', s, 1) - g('ref', s, 1))
    for s in [s for s in rk if max(g(k, s, 1) for k in row) > 3 or max(g(k, s, 0) for k in row) > 1.5]:
        print(f"{s:8d} k/s {g('ref', s, 1):6.1f} {g('logs', s, 1):6.1f} {g('ours', s, 1):6.1f} | casts/min " + ' '.join(f"{g(k, s, 0):5.1f}" for k in row) + ' | hits/min ' + ' '.join(f"{g(k, s, 2):6.1f}" for k in row) + ' | hit k ' + ' '.join(f"{g(k, s, 3):6.1f}" for k in row))
