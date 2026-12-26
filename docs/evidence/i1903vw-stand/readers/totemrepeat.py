"""totemrepeat.py ARCHIVE|logs: consecutive Searing Magma hits of one totem: how often the same member again, the time between them, totems striking within one second, all totems' hits a second while any strikes."""
import sys, collections, statistics as S
def out(name, seq):
    same = n = 0; gap = []; par = []; busy = collections.Counter()
    for totems in seq:
        ev = []
        for h in totems.values():
            h.sort(); ev += [(t, id(h)) for t, _ in h]
            for (a, x), (b, y) in zip(h, h[1:]):
                n += 1; same += x == y; gap.append(b - a)
        ev.sort()
        for i in range(0, len(ev)):
            par.append(len({q for t, q in ev[max(0, i - 40):i + 1] if ev[i][0] - t <= 1}))
        for t, _ in ev: busy[id(totems), int(t)] += 1
    print(name, 'pairs', n, 'the same member again %.3f' % (same / n), 'between hits median %.2f s' % S.median(gap), 'totems striking at once mean %.2f most %d' % (S.mean(par), max(par)), 'hits a second while one strikes %.2f, most %d' % (S.mean(busy.values()), max(busy.values())))
if sys.argv[1] == 'logs':
    from logbase import *
    seq = []
    for run in RUNS:
        L = Log(run); d = collections.defaultdict(list); seq.append(d)
        for e in L.ev('DamageTaken', 'Friendlies', None, None):
            if e.get('abilityGameID') == 1246825 and e['type'] == 'damage' and e.get('targetID') in L.pl: d[e['sourceID'], e.get('sourceInstance')].append((L.t(e), e['targetID']))
    out('logs', seq)
else:
    from common import *
    seq = []
    for k, v in KEYS.items():
        d = collections.defaultdict(list); seq.append(d)
        for t, g, s in c.execute(f"select t,guid,source from damage_taken where run_id=? and spell=1246825 and guid in ({','.join(map(str, guids(k)))}) and t between ? and ?", (v[1], v[3], v[4])): d[s].append((t / 1000, g))
    out(sys.argv[1].split('/')[-1], seq)
