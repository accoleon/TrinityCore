#!/usr/bin/env python3
"""The first gather's stand per party (i1903bw check; i1903bv's reader with the stand cooldowns read from the rotation's casts): survival, the tank's health over the first 15 s of the stand, swings
taken in the gather, lust after the stand, the stand opener's casts, the tagger's ranged tags, route pull 10 (chain 21) and
the wipe recovery rows.
Usage: stand_check.py DB RUN SUFFIX...   (bot names = the stage's five names + the suffix)"""
import json, sqlite3, sys

db, run = sys.argv[1], int(sys.argv[2])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
NAMES = ["Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax"]
STAND_CDS = {132578, 119582, 1241059, 378081, 108271, 5394, 444995, 1966, 13750, 167105, 107574, 227847, 5217, 102543, 22812}
J = lambda p: json.loads(p) if p and p.startswith("{") else {}

print("party | stand s after chain begin | swings in gather (landed) | tank hp at stand, min 0-5/5-10/10-15 s | tank after stand"
      " | deaths 60 s | lust after stand (qualified at) | stand cooldowns cast at the stand / in the gather (g: s after chain begin) | tags (cast s, hp) | tagger hp at stand"
      " | route pull 10 (chain 21 begin s) | wipe: hold, resume, re-pull")
for suf in sys.argv[3:]:
    party = [n[:12 - len(suf)] + suf for n in NAMES]
    tank, tagger_names = "Viadok" + suf, set(party)
    rows = con.execute("select e.t,b.name,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? and b.name in (%s)"
                       " order by e.t" % ",".join("?" * len(party)), (run, *party)).fetchall()
    start = next((t for t, n, f, ty, p in rows if ty == "keystone" and '"running"' in p), None)
    if start is None:
        print(f"{suf} | no keystone start")
        continue
    c0 = stand = tdeath = None
    sw = [0, 0]
    hp_at_stand = None
    mins = [101.0, 101.0, 101.0]
    deaths = []
    lust = qual = None
    opener = {"cast": [], "missed": []}
    seen = {}
    tags = []
    tagger = None
    tagger_hp = None
    c21 = None
    wipe = []
    for t, n, f, ty, p in rows:
        d = J(p)
        if ty == "chain" and n == tank and d.get("chain") == 12:
            r = d.get("result")
            if r == "begin" and c0 is None:
                c0 = t
            elif r == "stand" and c0 and stand is None:
                stand = t
                hp_at_stand = d.get("tank_hp_pct")
            elif r == "stand_plan" and c0:
                tagger = d.get("tagger")
        if ty == "chain" and n == tank and d.get("chain") == 21 and d.get("result") == "begin" and c21 is None:
            c21 = t
        if ty == "chain" and d.get("result") in ("tag_cast", "tag_handback") and c0:
            tags.append(f"{d['result'].replace('tag_', '')} {(t - c0) / 1000:.1f} {d.get('hp_pct', 0):.0f}%")
        if c0 and stand is None and n == tank and f == "damage" and ty == "taken" and d.get("spell") == 0:
            sw[0] += 1
            if d.get("outcome") not in ("dodge", "parry", "miss"):
                sw[1] += 1
        if stand and n == tank and f == "damage" and ty == "taken" and d.get("max_hp"):
            k = int((t - stand) // 5000)
            if 0 <= k < 3:
                mins[k] = min(mins[k], 100.0 * d["hp"] / d["max_hp"])
        if stand and tagger and n == tagger and tagger_hp is None and t >= stand and f == "damage" and ty == "taken" and d.get("max_hp"):
            tagger_hp = 100.0 * d["hp"] / d["max_hp"]
        if ty == "died" and c0 and t >= c0:
            deaths.append(t)
            if n == tank and stand and tdeath is None and t >= stand:
                tdeath = t
        if ty == "keystone_lust" and c0 and qual is None:
            qual = (t, d.get("at"))
        if ty == "lust_order" and d.get("what") != "refused" and lust is None and c0:
            lust = t
        # The reference stand cooldowns, from the rotation's own casts: "cast" = the first cast of each (member, spell) from
        # the stand to 15 s after it; "missed" here = cast while the gather was drawn (chain begin to the stand).
        if c0 and ((f == "cooldown" and ty == "cast") or (f == "rotation" and ty in ("cast_verified", "cast_unverified"))) \
                and d.get("spell") in STAND_CDS and (n, d["spell"]) not in seen:
            if stand is None:
                seen[(n, d["spell"])] = t
                opener["missed"].append(f"{d['spell']}@{(t - c0) / 1000:.1f}g")
            elif t <= stand + 15000:
                seen[(n, d["spell"])] = t
                opener["cast"].append(f"{d['spell']}@{(t - stand) / 1000:.1f}")
        if f in ("recovery", "wipe") and ty in ("wipe_hold", "wipe_hold_end", "resume", "wipe") and c0:
            wipe.append(f"{ty} {(t - start) / 1000:.0f}")
        if f == "pull" and ty == "pull" and d.get("result") == "pulling" and wipe and "pull" not in wipe[-1]:
            wipe.append(f"pull {(t - start) / 1000:.0f}")
    if c0 is None:
        print(f"{suf} | no chain 12")
        continue
    S = lambda x: f"{(x - stand) / 1000:.1f}" if (x and stand) else "-"
    mm = "/".join("-" if m > 100 else f"{m:.0f}" for m in mins)
    d60 = len([t for t in deaths if stand and t <= stand + 60000]) if stand else len(deaths)
    whold = sorted(set(w.split()[0] for w in wipe))
    print(f"{suf} | " + (f"{(stand - c0) / 1000:.1f}" if stand else "-") + f" | {sw[0]} ({sw[1]}) | "
          + (f"{hp_at_stand:.0f}%" if hp_at_stand is not None else "-") + f", {mm} | "
          + (f"dies {S(tdeath)} s" if tdeath else "alive") + f" | {d60} | {S(lust)} ({S(qual[0]) if qual else '-'} {qual[1] if qual else ''})"
          + f" | {len(opener['cast'])} [{' '.join(opener['cast'])}] / {len(opener['missed'])} [{' '.join(opener['missed'])}]"
          + f" | {tagger}: {'; '.join(tags) or '-'} | " + (f"{tagger_hp:.0f}%" if tagger_hp is not None else "-")
          + f" | " + (f"{(c21 - start) / 1000:.0f}" if c21 else "no") + f" | {', '.join(wipe[:8]) or '-'}")
