"""passages.py PK: for every recorded concealed passage (PK: the pickles of ../../i1903mj/readers/mj.py) the damage its members took and dealt from its choice to its end, by spell, whether a
member was in the open at the end, and how long the party would have waited at the start for the damage on a member (its last tick after everybody stood there)."""
import collections as C, pickle, sys
from pathlib import Path
for f in sorted(Path(sys.argv[1]).glob('*.pkl')):
    P = pickle.load(open(f, 'rb')); ev = P['ev']; of = lambda y: [e for e in ev if (e[2], e[3]) == ('passage', y)]
    for m in of('means'):
        if m[4]['means'] != 'conceal': continue
        take = next(e[0] for e in of('step') if e[0] > m[0] and e[4]['step'] == 'take'); walk = next(e[0] for e in of('step') if e[0] > m[0] and e[4]['step'] == 'walk'); r = next(e for e in of('result') if e[0] > m[0])
        hurt = C.defaultdict(list); dealt = C.Counter()
        for i, e in enumerate(ev):
            if not m[0] <= e[0] <= r[0] or e[2] != 'damage': continue
            if e[3] == 'taken' and ev.index(r) > i: hurt[P['mem'].get(e[1]), e[4]['spell']].append(e[0])
            if e[3] == 'done' and ev.index(r) > i: dealt[P['mem'].get(e[1]), e[4]['spell']] += 1
        open_ = [P['mem'][e[1]] for e in of('member') if abs(e[0] - r[0]) < .05 and not e[4]['concealed']]
        wait = max([max(v) - take for v in hurt.values()] + [0.0])
        print(f"{P['s']} +{P['lv']} at {m[0]:.0f} s: {r[4]['result']} | all placed {take - m[0]:.1f} s, walk from {walk - m[0]:.1f} s, end {r[0] - m[0]:.1f} s | damage taken before the end", {k: f'{len(v)} ticks, {v[0] - m[0]:.1f} to {v[-1] - m[0]:.1f} s' for k, v in hurt.items()}, '| dealt before the end', dict(dealt), '| not concealed at the end', open_, f'| wait it would have cost {max(0.0, wait):.1f} s')
