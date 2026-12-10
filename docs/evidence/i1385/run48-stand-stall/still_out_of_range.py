# Every bot's still spells with its target out of range, whatever layer holds it: a run of out-of-range cast refusals
# (no cast landing between) whose positions stay within 1 yd of the first, longer than 10 s.
# With a third argument only the bots whose name ends in it (parallel pulls of several rosters overlap in time).
# usage: python3 -I still_out_of_range.py <bots-events.sqlite> <encounter id> [name suffix]
import sqlite3, sys, collections, math
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); enc = int(sys.argv[2])
t0, t1 = db.execute('select opened_ms,ended_ms from encounter where id=?', (enc,)).fetchone()
suffix = sys.argv[3] if len(sys.argv) > 3 else ''
names = {g: n for g, n in db.execute('select guid,name from bot') if n.endswith(suffix)}
ev = collections.defaultdict(list)
for g, t, x, y, typ, p in db.execute("""select guid,t,x,y,type,payload from event where feature='rotation'
        and type in ('cast_refused','cast_verified') and t between ? and ? order by t""", (t0, t1)):
    ev[g].append((t, x, y, typ == 'cast_refused' and 'OUT_OF_RANGE' in p))
found = 0
for g, rs in ev.items():
    if g not in names: continue
    run = []
    def flush():
        global found
        if len(run) >= 2 and run[-1][0] - run[0][0] > 10000:
            found += 1
            print(names[g], round((run[0][0] - t0) / 1000, 1), round((run[-1][0] - run[0][0]) / 1000, 1), 's at', round(run[0][1], 2), round(run[0][2], 2), len(run), 'refusals')
    for t, x, y, oor in rs:
        if oor and run and math.hypot(x - run[0][1], y - run[0][2]) < 1.0:
            run.append((t, x, y))
        else:
            flush(); run = [(t, x, y)] if oor else []
    flush()
print('still over 10 s with the target out of range:', found)
