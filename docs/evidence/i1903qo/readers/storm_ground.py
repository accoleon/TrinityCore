"""What lies in the eye at each Frozen Tempest: the boss, the Snowdrifts (Server.log), the Raging Squalls (reach_seen/hazard rows of the members),
the members' places at the storm's start and their pushes; how much of each drift no squall's touch area covers.
storm_ground.py DB RUN Server.log(.zst parts...)"""
import json, math, re, sqlite3, subprocess, sys, collections
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2])
kill = re.compile(r"\[(\d+)\] i(\d+) Fractured Shivercore")
at = re.compile(r"Snowdrift \(areatrigger 37676\) created at ([\d.-]+) ([\d.-]+)")
tem = re.compile(r"\[(\d+)\] Sentinel of Winter \S+ instance (\d+): event Frozen Tempest")
drifts, storms, last = collections.defaultdict(list), collections.defaultdict(list), None
for part in sys.argv[3:]:
    for line in subprocess.run(["zstdcat", "-f", part], capture_output=True, text=True, errors="replace").stdout.splitlines():
        if m := at.search(line): last = (float(m[1]), float(m[2]))
        elif (m := kill.search(line)) and last: drifts[int(m[2])].append((int(m[1]), *last)); last = None
        elif m := tem.search(line): storms[int(m[2])].append(int(m[1]))
for eid, inst, op, en in db.execute("select id,instance_id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3208 order by id", (run,)).fetchall():
    pl = dict(db.execute("select guid,name from encounter_player where encounter=?", (eid,))); gs = ",".join(map(str, pl))
    casts = [(t, d["caster_x"], d["caster_y"]) for t, p in db.execute("select t,payload from event where run_id=? and t between ? and ? and type='enemy_cast_begin' and payload like '%1235656%'", (run, op, en)) if (d := json.loads(p)).get("instance_id") == inst and d["spell"] == 1235656]
    squalls = {}
    rows = db.execute(f"select t,guid,type,x,y,payload from event where run_id=? and guid in ({gs}) and t between ? and ? order by t", (run, op, en)).fetchall()
    for n, (t, bx, by) in enumerate(casts, 1):
        game = storms[inst][n - 1]; prev = storms[inst][n - 2] if n > 1 else 0
        own = [(x, y) for g, x, y in drifts[inst] if prev < g < game + 12000 and g > prev + 12000]
        # the squalls' places seen in the last 12 s before and in the storm, each by its landing group: near places are one creature
        sq = []
        for t2, g, ty, x, y, p in rows:
            if not (t - 25000 <= t2 <= t + 12000): continue
            d = json.loads(p)
            if ty == "hazard" and d.get("reach_entry") == 244696 and d.get("hazard_x"): spot = (d["hazard_x"], d["hazard_y"])
            elif ty == "started" and d.get("spell") == 1235641: spot = (d["origin_x"], d["origin_y"])
            else: continue
            if all(math.hypot(spot[0] - a, spot[1] - b) > 3 for a, b in sq): sq.append(spot)
        dist = lambda a: round(math.hypot(a[0] - bx, a[1] - by), 1)
        free = []
        for dx, dy in own:
            cells = [(dx + i * .5, dy + j * .5) for i in range(-8, 9) for j in range(-8, 9) if math.hypot(i, j) <= 8 and math.hypot(dx + i * .5 - bx, dy + j * .5 - by) <= 9]
            f = lambda r: 100 * sum(all(math.hypot(a - u, b - v) > r for u, v in sq) for a, b in cells) / max(1, len(cells))
            free.append(f"{f(4.0):.0f}/{f(5.5):.0f} %")
        push = collections.Counter(g for t2, g, ty, x, y, p in rows if ty == "started" and t + 3500 <= t2 <= t + 12500 and '"spell":0' in p)
        where = {pl[g]: next(((round(x, 1), round(y, 1)) for t2, g2, ty, x, y, p in reversed(rows) if g2 == g and x and t2 <= t + 4300), None) for g in pl}
        print(f"enc {eid} storm {n} at {(t - op) / 1000:.0f} s boss {bx:.1f},{by:.1f}; drifts {[(a, dist(a)) for a in own]} free of touch at 4 / 5.5 yd: {free}; squalls seen {[(round(a[0], 1), round(a[1], 1), dist(a)) for a in sq]}")
        print("     pushes", sum(push.values()), {pl[g]: c for g, c in push.items()}, "places", {k: (v, dist(v)) for k, v in where.items() if v})
