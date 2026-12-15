"""Retail Frost Mage per ability from a `wcl-ref events --json` dump: per Frost player, per ability the k/s, hits,
damage per hit, casts/min, and the buff/debuff application counts.
usage: wcl_frost.py <events.json>"""
import json, sys, collections
d = json.load(open(sys.argv[1]))
for k in d['kills']:
    dur = k['duration_s']
    ev = [e for e in k['events'] if str(e.get('source', '')).startswith('Mage-Frost')]
    for src in sorted({e['source'] for e in ev}):
        es = [e for e in ev if e['source'] == src]
        dmg = collections.Counter(); hits = collections.Counter(); casts = collections.Counter(); other = collections.Counter()
        for e in es:
            if e['type'] == 'damage':
                dmg[e['ability']] += e.get('amount', 0) + (e.get('absorbed') or 0); hits[e['ability']] += 1
            elif e['type'] == 'cast':
                casts[e['ability']] += 1
            else:
                other[(e['ability'], e['type'])] += 1
        print('== %s#%s %s  %.1f s  %.1f k/s (these abilities)' % (k['report'], k['fight'], src, dur, sum(dmg.values()) / dur / 1e3))
        for a, v in dmg.most_common():
            print('   %-8d %-22s %6.1f k/s  hits %4d  per hit %7.0f' % (a, d['ability_names'].get(str(a), '')[:22], v / dur / 1e3, hits[a], v / hits[a]))
        print('   casts/min: ' + ' '.join('%d %s:%.2f' % (a, d['ability_names'].get(str(a), '')[:14], n * 60 / dur) for a, n in casts.most_common()))
        print('   other: ' + ' '.join('%d/%s:%d' % (a, t, n) for (a, t), n in sorted(other.items())))
