"""The projection's `SpikeLine` against what members really lose: at every second of the references' trash fights, the largest spike of a creature alive plus 5 s of the
others' rates (bot_gather_incoming, a member's share a quarter), beside the most health the worst member other than the tank then lost in 5 s and its health. The loss is after
absorbs, before healing, scaled 10% a level to +24. usage: uv run ... spikeline.py"""
import collections, statistics as st, refs, simlib as Z
A = refs.A; m = A.mpc(); X, S = Z.X, Z.S; W = set(S.HP)
RO = {**{k: v for k, v in S.RO.items()}, 245855: 153.7e3, 241816: 104.3e3}; SPK = dict(S.SPK); SPK.update(S.LOGGED); SPK.update({245855: 1337e3, 241816: 996e3, 241813: 517e3, 241814: 618e3, 241808: 0, 241809: 0})
LV = {'26582959': 24, '22980036': 21, '27700909': 22, '27681167': 23, '27596246': 25}; ROWS = []
for rid, lv in LV.items():
    R = m.resolve_ref(rid, m.WclCache(m.runtime_root() / 'cache' / 'warcraftlogs')); ac, _ = R.master(); tank = next(i for i, p in R.players().items() if p['role'] == 'tank'); f = 1.1 ** (24 - lv)
    name, out, F, dps, b = refs.rows(rid, m); loss = collections.defaultdict(collections.Counter); hurt = collections.defaultdict(dict)
    for e in R.events('DamageTaken', 'Friendlies', 0, None, check=False):
        g = ac.get(e.get('sourceID'), {}).get('gameID'); t = int(R.fs(e['timestamp'])); p = e.get('targetID')
        if p not in R.players() or p == tank or g not in W | {245855}: continue
        loss[p][t] += (e.get('amount') or 0) * f
        if e.get('hitPoints') and e.get('maxHitPoints'): hurt[p][t] = min(hurt[p].get(t, 100), 100 * e['hitPoints'] / e['maxHitPoints'])
    B = {n: (lo, hi) for n, lo, hi in b}
    for t in range(0, int(b[-1][2])):
        if any(B[k][0] <= t < B[k][1] for k in ('The Hoardmonger', 'Sentinel of Winter', 'Nanea', 'Nalorakk')): continue
        al = [x[3] for x in F.values() if x[0] <= t and x[1] > t]
        if len(al) < 3: continue
        e = max(al, key=lambda e: SPK.get(e, 0)); rest = sum(RO.get(x, 0) for x in al if x != e) * 1.14 / 4 * 5; act = max((sum(loss[p][s] for s in range(t, t + 5)) for p in loss), default=0); low = min((hurt[p][s] for p in hurt for s in range(t, t + 5) if s in hurt[p]), default=100)
        ROWS.append((name, e, len(al), SPK.get(e, 0), rest, act, low, t))
print('| largest spike of | seconds | creatures alive | spike k | 5 s of the rest k | the line k | the worst member lost in the next 5 s k: median / 90% / most | seconds over the line | lowest health % |\n|' + '---|' * 9)
q = lambda v, p: sorted(v)[int(p * (len(v) - 1))]
for e in sorted({r[1] for r in ROWS}):
    for lab, sel in (('', lambda r: True), (' with 100k+ of rest a member', lambda r: r[4] > 500e3 * 1.14 / 4 * 1)):
        v = [r for r in ROWS if r[1] == e and sel(r)]
        if len(v) < 10: continue
        a = [r[5] / 1e3 for r in v]; print(f"| {e}{lab} | {len(v)} | {st.mean(r[2] for r in v):.1f} | {v[0][3] / 1e3:.0f} | {st.mean(r[4] for r in v) / 1e3:.0f} | {st.mean(r[3] + r[4] for r in v) / 1e3:.0f} | {q(a, .5):.0f} / {q(a, .9):.0f} / {max(a):.0f} | {100 * sum(r[5] > r[3] + r[4] for r in v) / len(v):.0f}% | {min(r[6] for r in v):.0f} |")
