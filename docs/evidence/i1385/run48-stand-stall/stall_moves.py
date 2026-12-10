# For each ranged arc stall (stand_stalls.py's rule: `encounter stand` kind ranged re-logged 3+ times, no_go_yd unchanged,
# spot over 2 yd away) the stand's move orders in it (`encounter move` rows: how many sent the bot to a point under it,
# dest_yd < 1 yd, and how many of those were a detour) and the out-of-range cast refusals in it.
# A second table counts every bot's move orders to a point under it over the pull.
# With a third argument only the bots whose name ends in it (parallel pulls of several rosters overlap in time).
# usage: python3 -I stall_moves.py <bots-events.sqlite> <encounter id> [name suffix]
import sqlite3, json, sys, collections
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); enc = int(sys.argv[2])
t0, t1 = db.execute('select opened_ms,ended_ms from encounter where id=?', (enc,)).fetchone()
t1 = t1 or 1 << 62
suffix = sys.argv[3] if len(sys.argv) > 3 else ''
names = {g: n for g, n in db.execute('select guid,name from bot') if n.endswith(suffix)}
rows = collections.defaultdict(list)
for g, t, p in db.execute("select guid,t,payload from event where feature='encounter' and type='stand' and t between ? and ? order by t", (t0, t1)):
    p = json.loads(p)
    if p['kind'] == 'ranged': rows[g].append((t, p))
def moves(g, a, b):
    return [json.loads(p) for (p,) in db.execute("select payload from event where guid=? and feature='encounter' and type='move' and t between ? and ?", (g, a, b))]
def oor(g, a, b):
    return db.execute("select count(*) from event where guid=? and feature='rotation' and type='cast_refused' and payload like '%OUT_OF_RANGE%' and t between ? and ?", (g, a, b)).fetchone()[0]
print('name start_s still_s target moves under_bot under_bot_detoured out_of_range_refusals')
for g, rs in rows.items():
    if g not in names: continue
    runs = []; cur = []
    for t, p in rs:
        if cur and abs(p['no_go_yd'] - cur[-1][1]['no_go_yd']) < 0.3 and p['spot_yd'] > 2 and t - cur[-1][0] <= 6000: cur.append((t, p))
        else:
            if len(cur) >= 3: runs.append(cur)
            cur = [(t, p)] if p['spot_yd'] > 2 else []
    if len(cur) >= 3: runs.append(cur)
    for r in runs:
        a, b = r[0][0], r[-1][0]
        m = moves(g, a, b)
        under = [x for x in m if x['dest_yd'] < 1.0 and x['spot_yd'] > 2.0]
        print(names[g], round((a - t0) / 1000, 1), round((b - a) / 1000, 1), r[0][1]['target'], len(m), len(under),
              sum(1 for x in under if x['detoured']), oor(g, a, b))
print()
print('name moves under_bot under_bot_detoured')
for g, n, u, d in db.execute("""select guid, count(*), sum(json_extract(payload,'$.dest_yd')<1.0 and json_extract(payload,'$.spot_yd')>2.0),
        sum(json_extract(payload,'$.dest_yd')<1.0 and json_extract(payload,'$.spot_yd')>2.0 and json_extract(payload,'$.detoured'))
        from event where feature='encounter' and type='move' and t between ? and ? group by guid order by 3 desc""", (t0, t1)):
    if g in names: print(names[g], n, u, d)
