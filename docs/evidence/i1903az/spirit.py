#!/usr/bin/env python3
"""Spirit of Hunger fights of one party: from the first hit on a Spirit of Hunger (245855) to its kill or the wipe -
duration, the party's damage done per target (Spirit, Starvation Effigies, others), the Effigies' first hit and kill, damage
taken per member by source ability, deaths, and the defensive/healing cooldowns cast. Usage: spirit.py DB RUN_ID SUFFIX"""
import collections, json, sqlite3, sys
db, run_id, suf = sys.argv[1], int(sys.argv[2]), sys.argv[3]
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
party = {f"{n}{suf}" for n in ("Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax")}
rows = con.execute("select e.t,b.name,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? order by e.t",
                   (run_id,)).fetchall()
start = next(t for t, n, f, ty, p in rows if n in party and ty == "keystone" and '"running"' in p)
SPIRIT = 245855
fights, cur = [], None
for t, n, f, ty, p in rows:
    if n not in party or not p.startswith("{"):
        continue
    s = (t - start) / 1000
    d = json.loads(p)
    if f == "damage" and ty == "done" and d.get("target_entry") == SPIRIT and (cur is None or cur.get("end")):
        if cur is None or d.get("target_guid") != cur["guid"]:
            cur = {"guid": d["target_guid"], "t0": s, "end": None, "done": collections.Counter(), "taken": collections.defaultdict(collections.Counter),
                   "first": {}, "killed": {}, "deaths": [], "cds": []}
            fights.append(cur)
    if cur is None or cur["end"] is not None:
        continue
    if f == "damage" and ty == "done":
        key = (d.get("target"), d.get("target_entry"))
        cur["done"][key] += d.get("amount", 0)
        cur["first"].setdefault(d.get("target_guid"), (s, d.get("target")))
        if d.get("killed"):
            cur["killed"][d.get("target_guid")] = (s, d.get("target"))
            if d.get("target_guid") == cur["guid"]:
                cur["end"] = (s, "killed")
    elif f == "damage" and ty == "taken":
        cur["taken"][n][(d.get("source"), d.get("spell"))] += d.get("damage", 0) + d.get("absorbed", 0)
    elif f == "death" and ty == "died":
        cur["deaths"].append(f"{s:.1f} {n} by {d.get('killer_name')}")
        if len(cur["deaths"]) >= 5:
            cur["end"] = (s, "wipe")
    elif f == "cooldown" and ty == "cast":
        cur["cds"].append(f"{s:.1f} {n[:5]} {d.get('spell')}")
for c in fights:
    end, why = c["end"] or (None, "open")
    dur = (end - c["t0"]) if end else float("nan")
    print(f"== Spirit {c['guid'][-6:]} first hit {c['t0']:.1f} s, {why} at {end} ({dur:.1f} s)")
    for (name, entry), v in c["done"].most_common(8):
        print(f"   done {v/1e6:7.2f}M  {name} ({entry})")
    for g, (s, name) in sorted(c["first"].items(), key=lambda kv: kv[1][0]):
        if "Effigy" in str(name) or "Spirit" in str(name):
            k = c["killed"].get(g)
            print(f"   {name:20s} first hit {s - c['t0']:6.1f} s  killed {f'{k[0] - c[chr(116)+chr(48)]:6.1f} s' if k else '-'}")
    for n, cnt in sorted(c["taken"].items()):
        tot = sum(cnt.values())
        print(f"   {n:14s} taken {tot/1e6:6.2f}M " + ", ".join(f"{k[0]}:{k[1]} {v/1e6:.2f}M" for k, v in cnt.most_common(4)))
    print("   deaths:", "; ".join(c["deaths"]) or "none")
    print("   cooldowns:", ", ".join(c["cds"][:30]))
