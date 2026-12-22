"""The replay's cases from our stored runs, one line each: every external cast (with the hit it was for and whether it reached the member) and every death that had Blessing of Sacrifice or Blessing of Protection ready with its paladin alive (its first projection in the 8 s before it).
usage: replay_cases.py DB:RUN[,RUN] ... > replay.tsv. Columns: kind run t party class tank alive_ms hp before after split_or_-1 by_ability driver_spell cross_ms outcome sac_ready bop_ready school paladin_hp driver_pct (the driver's own damage) dist radius left_ms loh (Lay on Hands ready) path (ms:health:lowest after the first projection, `;` between) killer.
`LeaveMs` is not stored, so for a cast of a circle around its caster the member's distance, the radius and the cast's time left are read from the positions; `outcome` is what the member's `taken` rows say afterwards."""
import collections as C, json, sqlite3, sys
HIT = {1238687: 1238725, 1240280: None}  # a cast whose hits carry another id
CIRCLE = {1240280: 12.0}  # casts of a circle around the caster: radius
CL = {1: "Warrior", 2: "Paladin", 4: "Rogue", 6: "DeathKnight", 7: "Shaman"}
print("#kind run t party class tank ahead_ms hp before after split by_ability driver cross_ms outcome sac bop school paladin_hp driver_pct dist radius left_ms loh path killer".replace(" ", "\t"))
for arg in sys.argv[1:]:
    db, runs = arg.split(":"); c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); tag = db.split("/")[-1].split(".")[0]
    for run in map(int, runs.split(",")):
        who = {g: (n, cl) for g, n, cl in c.execute("select guid,name,class from bot where guid in (select distinct guid from event where run_id=? and map=2825)", (run,))}
        byname = {n: g for g, (n, _) in who.items()}
        t0 = c.execute("select min(t) from event where run_id=? and map=2825", (run,)).fetchone()[0]
        rows = [(t - t0, g, ty, json.loads(p)) for t, g, ty, p in c.execute("select t,guid,type,payload from event where run_id=? and type in ('taken','died','cast_verified','external','deadly') order by t,id", (run,))]
        taken, casts, dead, died = (C.defaultdict(list) for _ in range(4))
        for t, g, ty, d in rows:
            if ty == "taken": taken[g].append((t, d))
            elif ty == "cast_verified" and d.get("spell") in (6940, 1022, 633): casts[(g, d["spell"])].append(t)
            elif ty == "deadly": dead[d["member"]].append((t, d))
            elif ty == "died": died[g].append(t)
        pal = lambda g: next((x for x in who if who[x][0][-2:] == who[g][0][-2:] and who[x][1] == 2), None)
        def health(g, t):
            seen = [100 * d["hp"] / max(1, d["max_hp"]) for u, d in taken[g] if t - 4000 <= u <= t]
            return seen[-1] if seen else 100.0
        def path(g, u, end, x):
            if not x: return "-"
            low, hp, out = x["lowest_pct"], x["hp_pct"], []
            for v, d in sorted(dead[who[g][0]] + taken[g], key=lambda e: e[0]):
                if not u < v < end: continue
                if "lowest_pct" in d: low, hp = d["lowest_pct"], d["hp_pct"]
                else: hp = 100 * d["hp"] / max(1, d["max_hp"])
                out.append(f"{v - u}:{hp:.1f}:{low:.1f}")
            return ";".join(out) or "-"
        def circle(at, g, d):
            r = CIRCLE.get(d["driver_spell"])
            if not r: return 0, 0, 0
            begin = [(u, json.loads(p)) for u, p in c.execute("select t,payload from event where run_id=? and type='enemy_cast_begin' and t between ? and ? and payload like ? order by t desc", (run, at - 6000, at, f'%"spell":{d["driver_spell"]},%'))]
            u, b = next(x for x in begin if x[1]["caster_guid"] == d["driver_caster_guid"])
            x, y = c.execute("select x,y from event where run_id=? and guid=? and x is not null and t<=? order by t desc limit 1", (run, g, at)).fetchone()
            return round(((x - b["caster_x"]) ** 2 + (y - b["caster_y"]) ** 2) ** 0.5, 1), r, u + b["cast_ms"] - at
        def out(kind, t, g, *rest): print(kind, f"{tag}{run}", t, who[g][0][-2:], CL.get(who[g][1], "?"), int(who[g][1] == 6), *rest, sep="\t")
        for t, g, ty, d in rows:
            if ty == "external":
                tg, spell = d["target_guid"], d["driver_spell"]
                if tg not in who: continue
                hits = [(u - t, h) for u, h in taken[tg] if 0 <= u - t <= 12000 and h.get("spell") == HIT.get(spell, spell) and (h["damage"] or h.get("absorbed"))]
                school = hits[0][1]["school"] if hits else next((h["school"] for rs in taken.values() for _, h in rs if h.get("spell") == HIT.get(spell, spell)), 1)
                cross = hits[0][0] if hits else -1
                out("cast", t, tg, 0, round(d["hp_pct"], 1), round(d["before_lowest_pct"], 1), round(d["after_lowest_pct"], 1), round(d["split_pct"]), int(d["by_ability"]), spell, cross, "melee" if not spell else "landed" if hits else "not_landed", 1, 0, school, round(health(g, t)), round(d["driver_pct"]), *circle(t + t0, tg, d), 0, "-", d["driver"].split("'")[1])
            elif ty == "died" and g in who and d.get("instance"):
                p = pal(g)
                if p is None or p == g or any(t - 60000 < u < t - 100 for u in died[p]): continue
                on = lambda s, cd: int(not any(0 <= t - u < cd for u in casts[(p, s)]))
                sac, bop = on(6940, 120000), on(1022, 300000)
                loh = on(633, 600000)
                if not (sac or bop or loh): continue
                pr = [x for x in dead[who[g][0]] if 0 <= t - x[0] <= 8000]
                last = [h for u, h in taken[g] if t - 300 <= u <= t + 300]
                spell = last[-1].get("spell") or 0 if last else 0; school = last[-1]["school"] if last else 1
                # The projection nearest its start that names what killed it, else its first.
                named = [x for x in pr if (f"spell {spell} " in x[1]["drivers"]) ]
                u, x = (named or pr or [(t, None)])[0]
                out("death", u, g, t - u, round(x["hp_pct"], 1) if x else 0, round(x["lowest_pct"], 1) if x else 100, "-", 30, int(spell != 0), spell, t - u if x else -1, "died" if named else "other_driver" if pr else "not_projected", sac, bop, school, round(health(p, u)), 0, 0, 0, 0, loh, path(g, u, t, x), d["killer_name"])
