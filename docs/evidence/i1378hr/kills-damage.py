#!/usr/bin/env python3
"""Kills by entry and damage taken by source inside each hunt: kills-damage.py <events.sqlite> <rows.json> <bot>..."""
import collections, json, sqlite3, sys
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True); mine = {r[1] for r in json.load(open(sys.argv[2]))}
for bot in sys.argv[3:]:
    g, = db.execute("select guid from bot where name=?", (bot,)).fetchone()
    t = dict(db.execute("select type,min(t) from event where guid=? and subsystem='Prey' and feature='hunt' group by 1", (g,)))
    a, b = t['start'], t['end']; K = {}; D = collections.Counter(); mx = collections.defaultdict(set)
    for ts, f, y, p in db.execute("select t,feature,type,payload from event where guid=? and subsystem='Combat' and feature='damage' and t between ? and ?", (g, a, b)):
        p = json.loads(p)
        if y == 'taken': D[p['source_entry'], p['source']] += p['health_removed']; mx[ts // 1000].add(p['source_guid'])
        elif p.get('killed'): K[p['target_guid']] = (p['target_entry'], p['target'])
    k = collections.Counter(K.values())
    print(bot, 'kills of zone enemies:', sum(n for (e, _), n in k.items() if e in mine), {'%d %s' % e: n for e, n in k.items() if e[0] in mine})
    print('   other kills:', {'%d %s' % e: n for e, n in k.items() if e[0] not in mine})
    s = sum(D.values()) or 1
    print('   damage taken %d, zone enemies %d %%:' % (s, 100 * sum(n for (e, _), n in D.items() if e in mine) / s), ['%d %s %d' % (*e, n) for e, n in D.most_common(6)], 'most attackers in one second', max(map(len, mx.values()), default=0))
