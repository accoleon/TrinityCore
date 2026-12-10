# A pull's stand picker misses and off-floor moves, per bot (only the bots whose name ends in the suffix):
# - every run of `dps_spot_none` rows with no `dps_spot` row of the same bot between them, longer than 10 s;
# - the `island_exit` picks and the `stand_given_back` hand-backs;
# - the `encounter move` orders whose destination lies over 5 yd above or below the bot, or that had no path (type 8).
# usage: python3 -I no_spot.py <bots-events.sqlite> <encounter id> [name suffix]
import sqlite3, json, sys, collections
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); enc = int(sys.argv[2])
suffix = sys.argv[3] if len(sys.argv) > 3 else ''
t0, t1 = db.execute('select opened_ms,ended_ms from encounter where id=?', (enc,)).fetchone()
names = {g: n for g, n in db.execute('select guid,name from bot') if n.endswith(suffix)}
spots = collections.defaultdict(list)
exits, given, offfloor, nopath, moves = [], [], [], [], 0
for g, t, x, y, z, feature, typ, p in db.execute("""select guid,t,x,y,z,feature,type,payload from event
        where t between ? and ? and ((feature='spacing' and type='posture') or (feature='target' and type='stand_given_back')
        or (feature='encounter' and type='move')) order by t""", (t0, t1)):
    if g not in names: continue
    p = json.loads(p); s = round((t - t0) / 1000, 1)
    if feature == 'target':
        given.append(f"{names[g]} {s} s gave back {p['unit']} ({p['reason']}, {round(p['distance'], 1)} yd, dz {round(p['dz'], 1)}) at {round(x, 1)} {round(y, 1)} {round(z, 1)}")
    elif feature == 'encounter':
        moves += 1
        if p.get('dest_z') is not None and abs(p['dest_z'] - z) > 5: offfloor.append(f"{names[g]} {s} s dest_z {round(p['dest_z'], 1)} bot z {round(z, 1)}")
        if p.get('path_type') == 8: nopath.append(f"{names[g]} {s} s path_type 8 dest {round(p['dest_x'], 1)} {round(p['dest_y'], 1)} {round(p['dest_z'], 1)}")
    elif p.get('what') in ('dps_spot', 'dps_spot_none'):
        spots[g].append((t, p['what'], p, x, y, z))
        if p.get('from') == 'island_exit':
            exits.append(f"{names[g]} {s} s island_exit from {round(x, 1)} {round(y, 1)} {round(z, 1)} to {round(p['x'], 1)} {round(p['y'], 1)} {round(p['z'], 1)} victim {p['victim']}")
streaks = []
for g, rs in spots.items():
    run = []
    def flush():
        if len(run) >= 2 and run[-1][0] - run[0][0] > 10000:
            r0 = run[0]
            streaks.append(f"{names[g]} {round((r0[0] - t0) / 1000, 1)} s {round((run[-1][0] - r0[0]) / 1000, 1)} s {len(run)} rows at {round(r0[3], 1)} {round(r0[4], 1)} {round(r0[5], 1)} victim {r0[2]['victim']} reason {r0[2]['reason']}")
    for row in rs:
        if row[1] == 'dps_spot_none': run.append(row)
        else: flush(); run = []
    flush()
for title, rows in (('dps_spot_none streaks over 10 s', streaks), ('island exits', exits), ('given back', given),
                    ('encounter moves to a destination over 5 yd off the bot z', offfloor), ('encounter moves with no path', nopath)):
    print(f'{title}: {len(rows)}')
    for r in rows: print('  ' + r)
print('encounter moves:', moves)
