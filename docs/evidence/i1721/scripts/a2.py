import json, statistics as st
rep = json.load(open("reports.json"))
FIRST = {3470: 3316, 3445: 3317, 3497: 3318, 3429: 3319}
SECOND = {3421, 3455, 3420, 3492}
segs = []
for code, r in rep.items():
    names = {a['id']: (a['gameID'], a['name']) for a in r['masterData']['actors']}
    fs = sorted(r['fights'], key=lambda f: f['startTime'])
    for i, f in enumerate(fs):
        if f['encounterID'] not in FIRST or f['difficulty'] != 1: continue
        # walk back
        j = i - 1; trash = []
        while j >= 0 and fs[j]['encounterID'] == 0: trash.append(fs[j]); j -= 1
        prev = fs[j] if j >= 0 else None
        if prev and prev['encounterID'] in FIRST: continue  # a wipe on first boss or something else
        if prev and prev['encounterID'] == f['encounterID']: continue
        start_kind = 'report-start' if prev is None else 'after-%d' % prev['encounterID']
        trash.reverse()
        t0 = 0 if prev is None else prev['endTime']
        segs.append(dict(code=code, wing=FIRST[f['encounterID']], fight=f['id'], start=start_kind, t0=t0,
            pull=f['startTime'], first_trash=trash[0]['startTime'] if trash else None, prevzone=prev and prev['gameZone'] and prev['gameZone']['id'],
            trash=[(t['id'], t['startTime'], t['endTime'], (t['gameZone'] or {}).get('id'), t['boundingBox'], sorted({names.get(e['id'],(0,'?'))[1] for e in (t['enemyNPCs'] or [])})) for t in trash]))
json.dump(segs, open("segs.json","w"))
for w in (3316,3317,3318,3319):
    ss = [s for s in segs if s['wing']==w]
    print("== wing", w, len(ss))
    for s in ss:
        print(" ", s['code'], s['start'], "pull-t0 %.0fs" % ((s['pull']-s['t0'])/1000), "pull-firsttrash %s" % (None if s['first_trash'] is None else round((s['pull']-s['first_trash'])/1000)), "ntrash", len(s['trash']))
        for t in s['trash']:
            print("     ", round((t[1]-s['t0'])/1000), round((t[2]-t[1])/1000), t[3], t[4] and {k: round(v) for k,v in t[4].items()}, t[5])
