#!/usr/bin/env python3
"""Healing Rain 73921 hits per pulse and per kill of the Restoration Shaman bots of the listed encounters (Combat heal done
events, a pulse = the hits of one guid within 150 ms), the reference player's from ref-rain-events.txt (wcl-ref events,
a pulse = the heals at one 0.1 s timestamp), and Totemic Projection 108287 / Surging Totem 444995 casts.
usage: hits.py DB ENC[,ENC...] [NAME_LIKE]"""
import collections, json, re, sqlite3, sys
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
encs = [int(x) for x in sys.argv[2].split(',')]
like = sys.argv[3] if len(sys.argv) > 3 else 'Hahorx%'
def summary(label, sizes, n_hits, extra=''):
    h = collections.Counter(sizes)
    print('%-28s pulses %4d hits %4d per pulse %.2f  histogram %s %s' % (label, len(sizes), n_hits, n_hits / max(1, len(sizes)),
          ' '.join('%d:%d' % (k, h[k]) for k in sorted(h)), extra))
ref = collections.Counter()
for line in open(__file__.rsplit('/', 1)[0] + '/ref-rain-events.txt' if '/' in __file__ else 'ref-rain-events.txt'):
    m = re.match(r'\s*([\d.]+)\s+heal\s+Shaman-Restoration#10\s.*73921 Healing Rain', line)
    if m:
        ref[m.group(1)] += 1
summary('reference YrXcwT3CxzbGtPQg#1', list(ref.values()), sum(ref.values()), '(156.1 s)')
for e in encs:
    o, c = db.execute('select opened_ms, ended_ms from encounter where id=?', (e,)).fetchone()
    for g, n in db.execute('select guid, name from encounter_player where encounter=? and name like ?', (e, like)).fetchall():
        ts = [t for (t,) in db.execute("select t from event where guid=? and subsystem='Combat' and feature='heal' and type='done' and json_extract(payload,'$.spell')=73921 and t between ? and ? order by t", (g, o, c))]
        sizes, last = [], None
        for t in ts:
            if last is None or t - last > 150:
                sizes.append(0)
            sizes[-1] += 1
            last = t
        casts = collections.Counter()
        for s, k in db.execute("select json_extract(payload,'$.spell'), count(*) from event where guid=? and type in ('cast_verified','cast_unverified') and t between ? and ? group by 1", (g, o, c)):
            casts[str(s).split(' (-> ')[-1].rstrip(')')] += k
        summary('enc %d %s' % (e, n), sizes, len(ts), '(%.1f s; Surging Totem %d, Totemic Projection %d)' % ((c - o) / 1000, casts['444995'], casts['108287']))
