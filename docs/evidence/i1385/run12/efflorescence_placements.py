import sqlite3, sys
db, run, name = sys.argv[1], int(sys.argv[2]), sys.argv[3]
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
ts = sorted({r[0] for r in c.execute(
    "select e.t from event e join bot b on b.guid=e.guid where e.run_id=? and b.name=? and e.feature='heal' and e.type='done' and json_extract(e.payload,'$.spell')=81269",
    (run, name))})
enc = c.execute("select id,name,opened_ms,ended_ms from encounter where opened_ms>=(select started_ms from run where run_id=?) order by id", (run,)).fetchall()
def where(t):
    for i, n, o, e in enc:
        if o <= t <= e:
            return f"{n} t={(t-o)/1000:.1f}s"
    return "outside an encounter"
# An Efflorescence's heal ticks every 2000 ms from its creation (81262 period) and it lasts 30 s: a tick that is not a
# whole number of periods after the current one's first tick, or that is past its 30 s, belongs to a new Efflorescence.
places = []
for t in ts:
    if places:
        first, last = places[-1][0], places[-1][1]
        d = t - first
        k = round(d / 2000)
        if d <= 30500 and abs(d - k * 2000) <= 250:
            places[-1][1] = t
            places[-1][2] += 1
            continue
    places.append([t, t, 1])
print(f"Efflorescence placements for {name}, run {run}, read from its 81269 heal ticks (one placement = ticks on one 2 s clock within 30 s)")
prev = None
for s, e, n in places:
    gap = f"{(s-prev)/1000:5.1f}s" if prev else "    -"
    print(f"first tick {s}  {where(s):<30} ticks {n:2d}  span {(e-s)/1000:4.1f}s  since previous placement {gap}")
    prev = s
gaps = [(places[i][0]-places[i-1][0])/1000 for i in range(1, len(places))]
if gaps:
    gs = sorted(gaps)
    print(f"placements {len(places)}, ticks {len(ts)}, spacing median {gs[len(gs)//2]:.1f}s min {gs[0]:.1f}s max {gs[-1]:.1f}s")
