#!/usr/bin/env python3
"""The stored deaths of a bots-events archive for replay.cpp: deaths.py LABEL ARCHIVE.sqlite > rows. A party is five guids in a row, its tank the first."""
import collections, json, math, sqlite3, sys
label, db = sys.argv[1:3]
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
cls = dict(c.execute("select guid,class from bot"))
ev = c.execute("select run_id,t,guid,type,payload,x,y from event where feature='death' and type in ('died','revived') and map=2825 order by t").fetchall()
first = c.execute("select min(guid) from event where feature='pull' and type='stand_pack' and map=2825").fetchone()[0]
lo_of = lambda g: g - (g - first) % 5
back = collections.defaultdict(list)
for t, g, p in c.execute("select t,guid,payload from event where feature='recovery' and type='call' order by t"):
    p = json.loads(p); back[g].append((t, p["run_back_s"], p["encounter"], p["charges"]))
spent = collections.defaultdict(list)
for t, p in c.execute("select t,payload from event where type='order' and feature='controller' and payload like '%\"kind\":\"battle_res\"%' and payload like '%\"state\":\"landed\"%' order by t"):
    p = json.loads(p); g = p["target_guid"]; spent[lo_of(g)].append((t, g))
def role(g):
    party = [cls.get(x) for x in range(lo_of(g), lo_of(g) + 5)]
    return "tank" if cls[g] in (6, 10) else "healer" if cls[g] == (2 if 2 in party else 7) else "damage"
dead = collections.defaultdict(dict)
for r, t, g, typ, p, x, y in ev:
    lo = lo_of(g); d = dead[r, lo]
    if typ == "revived":
        d.pop(g, None); continue
    d = {k: v for k, v in d.items() if t - v < 600000}
    before = len(d); d[g] = t; dead[r, lo] = d
    alive = [m for m in range(lo, lo + 5) if m not in d and m in cls]
    b = next((b for b in back[g] if abs(b[0] - t) < 1500), (0, -1, False, 0))
    use = next((s[0] - t for s in spent[lo] if s[1] == g and 0 <= s[0] - t < 90000 and not any(h == g and ty == "died" and r2 == r and t < u < s[0] for r2, u, h, ty, *_ in ev)), -1)
    after = [(u - t, h) for (r2, u, h, ty, *_ ) in ev if r2 == r and ty == "died" and lo_of(h) == lo and t < u <= t + 30000]
    print("D", label, r, lo, t, role(g), cls[g], len(alive), int(any(role(m) == "tank" for m in alive)), int(any(role(m) == "healer" for m in alive)),
          b[1], int(b[2]), b[3], use, before, after[0][0] if after else -1, sep="\t")
    recent = sum(r2 == r and ty == "died" and lo_of(h) == lo and t - 15000 <= u < t for r2, u, h, ty, *_ in ev)
    if role(g) != "tank" or recent > 1:
        continue
    for m in alive:
        last = c.execute("select payload from event where guid=? and feature='damage' and type='taken' and t between ? and ? order by t desc limit 1", (m, t - 600000, t)).fetchone()
        last = json.loads(last[0]) if last else {}
        at = c.execute("select x,y from event where guid=? and t between ? and ? and x is not null order by abs(t-?) limit 1", (m, t - 3000, t + 3000, t)).fetchone() or (x, y)
        on = {json.loads(q[0]).get("source_guid") for q in c.execute("select payload from event where guid=? and feature='damage' and type='taken' and t between ? and ?", (m, t, t + 1000)) if json.loads(q[0])["kind"] == "melee"}
        print("M", role(m), cls[m], last.get("hp", 0) or 800000, last.get("max_hp", 0) or 800000, last.get("armor", 0), len(on), round(math.dist(at, (x, y)), 1), sep="\t")
