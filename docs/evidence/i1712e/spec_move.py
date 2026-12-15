import sqlite3, sys, collections, json
SPEC = {62:'Arcane',63:'Fire',64:'FrostMage',70:'Ret',71:'Arms',72:'Fury',73:'ProtWar',102:'Balance',103:'Feral',104:'Guardian',105:'RestoDru',250:'Blood',251:'FrostDK',252:'Unholy',253:'BM',254:'MM',256:'Disc',257:'HolyPr',65:'HolyPal',258:'Shadow',259:'Assa',262:'Ele',263:'Enh',264:'RestoSh',266:'Demo',270:'MW',577:'Havoc'}
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
encs = [int(x) for x in sys.argv[2].split(',')]
agg = collections.defaultdict(lambda: collections.Counter())
for e in encs:
    o, c = db.execute('select opened_ms, ended_ms from encounter where id=?', (e,)).fetchone()
    for guid, spec, role in db.execute('select guid,spec,role from encounter_player where encounter=?', (e,)):
        a = agg[SPEC.get(spec, spec)]
        a['dur'] += c - o; a['n'] += 1
        for w, mo, st, ca, odo in db.execute('select walking_ms, moving_other_ms, standing_ms, cast_ms, odometer_yd from segment where guid=? and opened_ms>=? and opened_ms<?', (guid, o, c)):
            a['walk'] += (w or 0) + (mo or 0); a['odo'] += odo or 0
        # refusals by reason
        for (pl,) in db.execute("select payload from event where guid=? and t between ? and ? and feature in ('rotation','facing') and type='cast_refused'", (guid, o, c)):
            r = json.loads(pl).get('result', '?')
            a['ref:' + r] += 1
        a['casts'] += db.execute("select count(*) from event where guid=? and t between ? and ? and feature='rotation' and type='cast_verified'", (guid, o, c)).fetchone()[0]
        a['swaps'] += db.execute("select count(*) from event where guid=? and t between ? and ? and feature='target' and type in ('assist','attack')", (guid, o, c)).fetchone()[0]
for s, a in sorted(agg.items(), key=lambda kv: str(kv[0])):
    mins = a['dur'] / 60000
    refs = sorted(((k[4:], v) for k, v in a.items() if k.startswith('ref:')), key=lambda kv: -kv[1])[:3]
    print('%-9s n=%2d moving %4.1f%% yd/min %5.1f casts/min %5.1f target-events/min %4.1f refused/min %s' % (s, a['n'], a['walk'] / a['dur'] * 100, a['odo'] / mins, a['casts'] / mins, a['swaps'] / mins, ', '.join('%s %.1f' % (k.replace('SPELL_FAILED_', ''), v / mins) for k, v in refs)))
