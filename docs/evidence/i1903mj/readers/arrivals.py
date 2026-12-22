#!/usr/bin/env python3
"""i1903mc's arrivals.py, members taken from the party (name suffix) of the event row: arrivals.py LABEL DB RUN. Creatures that joined a pack held 2 s or longer, from a bots-events archive: arrivals.py LABEL ARCHIVE.sqlite > rows.tsv"""
import bisect, collections, json, math, sqlite3, sys
label, db, run = sys.argv[1:4]
import collections as _C
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
bots = {n: (g, k) for g, n, k in c.execute("select guid,name,class from bot")}
held = collections.defaultdict(list); party = collections.defaultdict(list)
for n, (g, k) in bots.items(): party[n[-2:]].append(g)
name = {g: n for n, (g, k) in bots.items()}
for r, t, g, p in c.execute("select run_id,t,guid,payload from event where run_id="+run+" and feature='pull' and type='stand_pack' and map=2825 order by t"):
    p = json.loads(p)
    held[r, p["instance_id"], p["group"]].append((t, g, p["stand"], p["fighting"], p["tank_x"], p["tank_y"]))
for r, t, p in c.execute("select run_id,t,payload from event where run_id="+run+" and feature='pull' and type='engaged' and map=2825 order by t").fetchall():
    p = json.loads(p)
    rows = held.get((r, p["instance_id"], p["group"]))
    i = bisect.bisect_right(rows, (t,)) - 1 if rows else -1
    if i < 0 or t - rows[i][0] > 1500 or not rows[i][2] or rows[i][3] < 1:
        continue
    since, j = t, i
    while j >= 0 and rows[j][2] and since - rows[j][0] < 1500:
        since, j = rows[j][0], j - 1
    if t - since < 2000 or p.get("victim") not in bots:
        continue
    tank, (victim, cls) = rows[i][1], bots[p["victim"]]
    mem = ','.join(map(str, party[name[tank][-2:]]))
    at = c.execute("select x,y from event where guid=? and t between ? and ? and x is not null order by abs(t-?) limit 1", (victim, t - 3000, t + 3000, t)).fetchone() or (rows[i][4], rows[i][5])
    ev = c.execute("select t-?,guid,type,payload from event where t between ? and ? and guid in (" + mem + ") and ((feature='damage' and type in ('taken','done')) or (feature='death' and type='died')) and payload like ? order by t",
                   (t, t, t + 15000, "%" + p["guid"] + "%")).fetchall()
    struck = next((e[0] for e in ev if e[1] == tank and e[2] == "done"), -1)
    swings = [json.loads(e[3])["damage"] for e in ev if e[2] == "taken" and e[1] != tank and json.loads(e[3])["kind"] == "melee"]
    deaths = sum(e[2] == "died" and e[1] != tank for e in ev)
    print(label, name[tank][-2:], t, t - since, p["entry"], p["spawn_id"], "tank" if victim == tank else "member", cls,
          round(math.dist(at, (p["x"], p["y"])), 1), round(math.dist((rows[i][4], rows[i][5]), (p["x"], p["y"])), 1),
          round(math.dist(at, (rows[i][4], rows[i][5])), 1), struck, len(swings), sum(swings), deaths, sep="\t")
