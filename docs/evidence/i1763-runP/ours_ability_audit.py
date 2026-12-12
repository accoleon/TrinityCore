#!/usr/bin/env python3
"""Per-ability numbers of one of our pulls, the same way wcl_ability_audit.py reads the retail kill: the bots'
Combat.damage.taken events between the encounter's open and end, per ability the events split by the hit's
original amount (direct hit and periodic tick differ), events per player, the interval between a player's events
and the damage per player (taken + absorbed). Usage: ours_ability_audit.py <bots-events.sqlite> <encounter id> [ids]"""
import collections, json, sqlite3, statistics, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
enc = int(sys.argv[2])
only = set(int(a) for a in sys.argv[3].split(',')) if len(sys.argv) > 3 else None
o, e, name, result = db.execute("select opened_ms, ended_ms, name, result from encounter where id=?", (enc,)).fetchone()
names = dict(db.execute("select guid, name from bot"))
rows = db.execute("select t, guid, payload from event where subsystem='Combat' and feature='damage' and type='taken' and t between ? and ? order by t",
                  (o, e)).fetchall()
by_ab = collections.defaultdict(list)
players = set()
for t, guid, payload in rows:
    p = json.loads(payload)
    players.add(guid)
    if only is None or p['spell'] in only:
        by_ab[p['spell']].append(((t - o) / 1000.0, names.get(guid, guid), p))
print(f"encounter {enc} {name} {result}: {(e - o) / 1000:.1f} s, {len(players)} players hit by anything")
for ab, es in sorted(by_ab.items()):
    kinds = collections.Counter(p['kind'] for _, _, p in es)
    print(f"\n== {ab}: {dict(kinds)}")
    orig = sorted({p['original'] for _, _, p in es})
    clusters = []
    for u in orig:
        if clusters and u <= clusters[-1][-1] * 1.25:
            clusters[-1].append(u)
        else:
            clusters.append([u])
    for c in clusters:
        lo, hi = c[0], c[-1]
        sub = [(t, n, p) for t, n, p in es if lo <= p['original'] <= hi]
        per_p = collections.Counter(n for _, n, _ in sub)
        last, gaps = {}, []
        for t, n, _ in sub:
            if n in last:
                gaps.append(round(t - last[n], 2))
            last[n] = t
        short = [g for g in gaps if g < 4]
        amt = [p['damage'] + p['absorbed'] for _, _, p in sub]
        print(f"  original {lo}-{hi}: {len(sub)} events, {len(per_p)} players, per player median {statistics.median(per_p.values())}"
              f" (min {min(per_p.values())}, max {max(per_p.values())}); taken+absorbed per event median {int(statistics.median(amt))}"
              f"; interval <4 s median {statistics.median(short) if short else '-'} (n {len(short)}); t {sub[0][0]:.1f}-{sub[-1][0]:.1f}")
    tot = collections.Counter()
    for _, n, p in es:
        tot[n] += p['damage'] + p['absorbed']
    v = sorted(tot.values())
    print(f"  total per player (taken+absorbed): median {int(statistics.median(v))}, min {v[0]}, max {v[-1]}, players hit {len(v)}")
