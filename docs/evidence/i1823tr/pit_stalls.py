"""Out-of-combat stalls of a raid's tank from Nek'zali the Soulcoiler's death (the raid's `pull kill` row for her in the
tank's instance; its first row past the door at x > 455 when there is none) to the twins' engage, every stretch >= 10 s in which the tank moved < 3 yd and neither dealt nor took damage nor fought a pull."""
import sqlite3, sys, math

db, tanks = sys.argv[1], sys.argv[2].split(",")
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
for tank in tanks:
    rows = con.execute(
        "select e.t, e.x, e.y, e.feature, e.type, coalesce(json_extract(payload,'$.name'),'') from event e join bot b on b.guid=e.guid "
        "where b.name=? and e.map=3004 order by e.id", (tank,)).fetchall()
    inst = con.execute(
        "select json_extract(payload,'$.instance_id') i from event e join bot b on b.guid=e.guid where b.name=? and e.feature='pull' "
        "and i is not null group by i order by count(*) desc limit 1", (tank,)).fetchone()
    died = inst and con.execute(
        "select min(t) from event where feature='pull' and type='kill' and json_extract(payload,'$.name')='Nek''zali the Soulcoiler' "
        "and json_extract(payload,'$.instance_id')=?", (inst[0],)).fetchone()[0]
    start = next((i for i, r in enumerate(rows) if r[0] >= died), None) if died else None
    if start is None:
        start = next((i for i, r in enumerate(rows) if r[1] and r[1] > 455), None)
    end = next((i for i, r in enumerate(rows) if r[4] == "engaged" and r[5] in ("Vexhul", "Ithraz")), len(rows))
    if start is None:
        print(tank, "never past the door"); continue
    seg = rows[start:end]
    fight = [r[0] for r in seg if r[3] in ("damage", "pull") and r[4] in ("done", "taken", "engaged", "pull")]
    stalls = []
    i = 0
    while i < len(seg):
        t0, x0, y0 = seg[i][0], seg[i][1], seg[i][2]
        j = i
        while j + 1 < len(seg) and math.hypot((seg[j + 1][1] or x0) - x0, (seg[j + 1][2] or y0) - y0) < 3:
            j += 1
        t1 = seg[j][0]
        if t1 - t0 >= 10000 and not any(t0 <= f <= t1 for f in fight):
            stalls.append((round((t1 - t0) / 1000, 1), round(x0), round(y0)))
        i = j + 1
    total = (seg[-1][0] - seg[0][0]) / 1000 if seg else 0
    print(f"{tank}: Nek'zali death to twins {total:.1f} s, stalls >= 10 s: {stalls if stalls else 'none'}")
