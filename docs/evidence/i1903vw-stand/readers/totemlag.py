"""totemlag.py ARCHIVE|logs: for each Searing Magma hit of one totem, how many hits of that totem lie since the member's last one (1: the very next); and for lags of totems with 5 living members, how the first five hits fall."""
import sys, collections
def out(name, seq, gapmax=0.6):
    lag = collections.Counter(); first = collections.Counter(); n = 0; dist = collections.Counter(); near = collections.Counter()
    for totems in seq:
        for h in totems.values():
            h.sort(); last = {}
            for i, (t, m) in enumerate(h):
                if m in last: lag[i - last[m][0]] += 1; near[round((t - last[m][1]) * 4) / 4] += 1
                last[m] = i, t
            for i in range(0, len(h) - 4):
                w = h[i:i + 5]
                if w[-1][0] - w[0][0] < 1.6: dist[len({m for _, m in w})] += 1
    s = sum(lag.values()); print(name, 'lag share', {k: round(v / s, 3) for k, v in sorted(lag.items())[:12]}, '| seconds since the last', {k: v for k, v in sorted(near.items())[:10]}, '| distinct members in five hits', {k: round(v / sum(dist.values()), 3) for k, v in sorted(dist.items())})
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
