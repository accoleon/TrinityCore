#!/usr/bin/env python3
"""Per Unholy Death Knight per pull: k/s, active %, casts/min, Soul Reaper refusals/min, refusals by spell and result,
idle gaps (Combat.metrics.idle_gap) and out_of_range rotation skips per spell.

Usage: dk.py <bots-events.sqlite> ENC[,ENC...]
"""
import collections, json, sqlite3, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?immutable=1', uri=True)
for e in [int(x) for x in sys.argv[2].split(',')]:
    o, c = db.execute('select opened_ms, ended_ms from encounter where id=?', (e,)).fetchone()
    d = (c - o) / 1000
    for guid, name, act in db.execute('select guid, name, active_ms from encounter_player where encounter=? and spec=252', (e,)):
        dmg = db.execute("select coalesce(sum(amount),0) from encounter_spell where encounter=? and guid=? and kind='damage'", (e, guid)).fetchone()[0]
        casts = collections.Counter(); ref = collections.Counter()
        for t, pl in db.execute("select type, payload from event where guid=? and t between ? and ? and feature='rotation' and type in ('cast_verified','cast_unverified','cast_refused')", (guid, o, c)):
            j = json.loads(pl)
            if t == 'cast_refused':
                ref[(j.get('spell'), j.get('result'))] += 1
            else:
                casts[str(j.get('spell'))] += 1
        sr = sum(v for (s, r), v in ref.items() if s == '343294')
        print(f"enc {e:3} {name:14} {d:6.1f}s  {dmg/d/1000:6.1f} k/s  active {100*act/1000/d:5.1f}%  casts/min {sum(casts.values())*60/d:5.1f}  "
              f"Soul Reaper casts/min {casts['343294']*60/d:4.1f} refusals/min {sr*60/d:4.1f}")
        gaps = [json.loads(pl)['gap_ms'] for (pl,) in db.execute("select payload from event where guid=? and type='idle_gap' and t between ? and ?", (guid, o, c))]
        oor = collections.Counter(json.loads(pl).get('spell') for (pl,) in db.execute(
            "select payload from event where guid=? and t between ? and ? and feature='rotation' and type='cast' and payload like '%out_of_range%'", (guid, o, c)))
        print(f"      idle gaps {len(gaps)} = {sum(gaps)/1000:.0f} s ({100*sum(gaps)/1000/d:.0f}% of the pull), over 8 s: {sum(1 for g in gaps if g > 8000)}; "
              f"out_of_range skips (5 s log rate): {dict(oor)}")
        for (s, r), v in ref.most_common(6):
            print(f"      refused {s:>8} {r:<34} {v*60/d:5.2f}/min")
