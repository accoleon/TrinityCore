#!/usr/bin/env python3
"""Per pull: Fury of Elune 202770 casts and line-of-sight refusals per minute per Balance Druid, and every
SPELL_FAILED_LINE_OF_SIGHT refusal of the pull's players by spell.

Usage: los.py <bots-events.sqlite> ENC [ENC ...]
"""
import collections
import json
import sqlite3
import sys

f = sys.argv[1]
db = sqlite3.connect(f'file:{f}?mode=ro', uri=True)
for e in map(int, sys.argv[2:]):
    o, c = db.execute('select opened_ms, ended_ms from encounter where id=?', (e,)).fetchone()
    mins = (c - o) / 60000
    players = dict(db.execute('select guid, name from encounter_player where encounter=?', (e,)))
    los = collections.Counter()
    for guid, payload in db.execute("select guid, payload from event where type='cast_refused' and t between ? and ?", (o, c)):
        if guid in players:
            p = json.loads(payload)
            if p.get('result_id') == 71:
                los[p['spell']] += 1
    line = []
    for guid, name in db.execute('select guid, name from encounter_player where encounter=? and spec=102', (e,)):
        casts = db.execute("select coalesce(sum(hits),0) from encounter_spell where encounter=? and guid=? and spell=202770 and kind='cast'", (e, guid)).fetchone()[0]
        ref = sum(1 for (p,) in db.execute("select payload from event where type='cast_refused' and guid=? and t between ? and ?", (guid, o, c))
                  if json.loads(p).get('spell') == '202770' and json.loads(p).get('result_id') == 71)
        line.append(f'{name} cast {casts / mins:.2f}/min refused-LOS {ref / mins:.2f}/min')
    print(f'enc {e} {c - o:.0f} ms: ' + '; '.join(line))
    print('   LOS refusals by spell (count):', dict(los.most_common()))
