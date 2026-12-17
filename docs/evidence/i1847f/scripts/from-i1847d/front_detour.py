#!/usr/bin/env python3
"""Per Twin Fangs pull: the `encounter front_detour` rows by `what` from the Vile Flood rise (168 s) to 190 s, and each
Sanguine Storm (1306876) impact's victims (one impact = the hits within 0.5 s), with where they stood.
Usage: front_detour.py <bots-events.sqlite> <encounter,...>"""
import sqlite3, sys, json, collections
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
tot = collections.Counter(); storm_tot = []
for eid in [int(x) for x in sys.argv[2].split(",")]:
    o, e = con.execute("select opened_ms, ended_ms from encounter where id=?", (eid,)).fetchone()
    guids = [g for g, in con.execute("select guid from encounter_player where encounter=?", (eid,))]
    q = ",".join("?" * len(guids))
    what = collections.Counter()
    for p, in con.execute(f"select payload from event where guid in ({q}) and feature='encounter' and type='front_detour' and t between ? and ?",
                          (*guids, o + 168000, o + 190000)):
        what[json.loads(p).get("what")] += 1
    hits = [(t, x, y) for t, x, y, p in con.execute(
        f"select t,x,y,payload from event where guid in ({q}) and type='taken' and t between ? and ? and json_extract(payload,'$.spell')=1306876 order by t",
        (*guids, o, e))]
    storms = []
    for t, x, y in hits:
        if storms and t - storms[-1][0] <= 500:
            storms[-1][1].append((x, y))
        else:
            storms.append((t, [(x, y)]))
    s = "; ".join(f"{(t - o) / 1000:.1f}s x{len(v)} at ({sum(a for a, _ in v) / len(v):.0f},{sum(b for _, b in v) / len(v):.0f})" for t, v in storms)
    print(f"encounter {eid}: front_detour 168-190 s {dict(what)}; Sanguine Storm impacts {len(storms)}, victims {len(hits)}, max on one impact "
          f"{max((len(v) for _, v in storms), default=0)}: {s}")
    tot.update(what); storm_tot += [len(v) for _, v in storms]
print("all front_detour", dict(tot), "storm victims per impact", sorted(storm_tot))
