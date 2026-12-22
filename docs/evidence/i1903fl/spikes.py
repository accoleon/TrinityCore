"""The most health one member other than the tank loses to an entry within 5 s, per fight with the entry, from logged runs, scaled to +24.

usage: uv run --no-project --with 'click>=8.5,<9' python3 spikes.py RUN_ID [RUN_ID...]

The definition of `bot_gather_incoming.other_spike`: health lost after absorbs, every creature of the entry together, the worst member of each fight (a
fight ends after 15 s without damage of the entry), the mean over the fights. Damage grows by 10% a keystone level. What one creature with no row costs in
the lane's default: 10 s of `other_dps`."""
import collections, statistics as st, sys
import after_clock as A
from second_sim import HP, RO, SPK
m = A.mpc(); V = collections.defaultdict(list); W = collections.defaultdict(collections.Counter); D = collections.defaultdict(list); names = {}
for rid in sys.argv[1:]:
    r = m.resolve_ref(rid, m.WclCache(m.runtime_root() / "cache" / "warcraftlogs")); actors, ab = r.master(); sc = 1.1 ** (24 - r.record['mythic_level'])
    ev = collections.defaultdict(list); tanked = collections.Counter()
    for e in r.events("DamageTaken", "Friendlies", 0, None, check=False):
        a = actors.get(e.get("sourceID"), {}); n = a.get("gameID"); t = actors.get(e.get("targetID"), {})
        if n in HP and t.get("type") == "Player":
            ev[n].append((r.fs(e["timestamp"]), e["targetID"], (e.get("amount") or 0) * sc, e.get("abilityGameID"), e.get("sourceInstance", 1))); names[n] = a.get("name")
            if e.get("abilityGameID") == 1: tanked[e["targetID"]] += e.get("amount") or 0
    tank = tanked.most_common(1)[0][0]
    for n, l in ev.items():
        l.sort(); fights = [[]]
        for x in l:
            if fights[-1] and x[0] - fights[-1][-1][0] > 15: fights.append([])
            fights[-1].append(x)
        for f in fights:
            best = 0; what = None
            for p in {x[1] for x in f} - {tank}:
                w = [x for x in f if x[1] == p]
                for i, x in enumerate(w):
                    s = [y for y in w[i:] if y[0] < x[0] + 5]; v = sum(y[2] for y in s)
                    if v > best: best = v; what = collections.Counter()
                    if v == best:
                        what = collections.Counter()
                        for y in s: what[ab.get(y[3], {}).get('name', y[3]) if isinstance(ab.get(y[3]), dict) else str(ab.get(y[3], y[3]))] += y[2]
            if sum(1 for _ in f) >= 5: V[n].append(best); D[n].append(len({x[4] for x in f}))
            if what: W[n].update(what)
print('| entry | fights | creatures a fight | spike at +24, mean M | median | largest | the default 10 s of other_dps | in the table | mostly |\n' + '|---' * 9 + '|')
for n, l in sorted(V.items()):
    print(f"| {n} {names[n]} | {len(l)} | {st.mean(D[n]):.1f} | {st.mean(l) / 1e6:.3f} | {st.median(l) / 1e6:.3f} | {max(l) / 1e6:.3f} | {RO[n] / 1e5:.3f} | {SPK[n] / 1e6:.3f} | " + ', '.join(f'{k} {100 * v / max(1, sum(W[n].values())):.0f}%' for k, v in W[n].most_common(2)) + ' |')
