"""Our stored runs: every external and group cooldown cast (target, what the projection named, what landed within its duration), then every death with the externals ready at it. usage: our_externals.py DB RUN ..."""
import json, sqlite3, sys, collections as C
AB = {6940: ("Sacrifice", 12, 120), 1022: ("Protection", 10, 300), 204018: ("Spellwarding", 10, 300), 633: ("Lay on Hands", 8, 600), 31821: ("Aura Mastery", 8, 180), 51052: ("Anti-Magic Zone", 6, 240), 97462: ("Rallying Cry", 10, 180)}
CL = {1: "Warrior", 2: "Paladin", 4: "Rogue", 6: "DeathKnight", 7: "Shaman", 10: "Monk", 11: "Druid"}
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); cls = {}
for run in map(int, sys.argv[2:]):
    who = {g: (n, cl) for g, n, cl in c.execute("select guid,name,class from bot where guid in (select distinct guid from event where run_id=? and map=2825)", (run,))}
    t0 = c.execute("select min(t) from event where run_id=? and map=2825", (run,)).fetchone()[0]; rows = [((t - t0) / 1000, g, ty, json.loads(p)) for t, g, ty, p in c.execute("select t,guid,type,payload from event where run_id=? and type in ('taken','died','cast_verified','external','group_cooldown','deadly') order by t,id", (run,))]
    taken = C.defaultdict(list); casts = C.defaultdict(list); byname = {n: g for g, (n, _) in who.items()}; dead = C.defaultdict(list)
    for t, g, ty, d in rows:
        if ty == "taken": taken[g].append((t, d))
        elif ty == "cast_verified" and d.get("spell") in AB: casts[(g, d["spell"])].append((t, d.get("target") or d.get("target_name")))
        elif ty == "deadly": dead[d["member"]].append((t, d))
    k = lambda g: CL.get(who.get(g, ("?", 0))[1], "?")
    party = lambda n: n[-2:]
    print(f"\n# {sys.argv[1]} run {run}\n## externals"); tot = C.Counter()
    for t, g, ty, d in rows:
        if ty != "external": continue
        tg = d["target_guid"]; w = [(u - t, h) for u, h in taken[tg] if 0 <= u - t <= 12]; ds = d["driver_spell"]
        cg = d["driver_caster_guid"]; hit = [x for x in w if ds and x[1].get("spell") and x[1]["damage"] + (x[1].get("absorbed") or 0) and str(x[1].get("source_guid", "")).split("-")[-1].isalnum() and int(str(x[1]["source_guid"]).split("-")[-1], 16) == cg]; what = "melee" if not ds else "landed" if hit else "not landed"
        tot[(k(tg), what, "deadly" if d["by_ability"] else "attrition")] += 1
        print(f"{t:.0f} {party(d['target'])} Sacrifice on {k(tg)} at {d['hp_pct']:.0f} % for {d['driver']}: before {d['before_lowest_pct']:.0f} % after {d['after_lowest_pct']:.0f} %; {what}" + (f" after {hit[0][0]:.1f} s for {100*hit[0][1]['damage']/hit[0][1]['max_hp']:.0f} %" if hit else ""))
    print("sum:", dict(tot)); print("## group cooldowns")
    gc = C.Counter()
    for t, g, ty, d in rows:
        if ty == "group_cooldown": gc[(d["spell_name"], d["members_deadly"], "order" if d.get("order_id") else "own")] += 1
    print(dict(gc)); print("## deaths"); D = C.Counter()
    for t, g, ty, d in rows:
        if ty != "died" or g not in who or not d.get("instance"): continue
        tag = party(who[g][0]); hits = [(u - t, h) for u, h in taken[g] if -8 <= u - t <= 0.3]; last = hits[-1][1] if hits else {}
        pal = next((x for x in who if party(who[x][0]) == tag and who[x][1] == 2), None)
        ready = []
        for s, (n, dur, cd) in AB.items():
            for own in [x for x in who if party(who[x][0]) == tag and {6940: 2, 1022: 2, 633: 2, 31821: 2, 51052: 6, 97462: 1}.get(s) == who[x][1]]:
                if not (s == 6940 and own == g) and not any(0 <= t - u < cd for u, _ in casts[(own, s)]): ready.append(n)
        pr = [x for x in dead[who[g][0]] if 0 <= t - x[0] <= 8]
        alive = pal is not None and not any(rty == "died" and rg == pal and t - 60 < rt < t - 0.1 for rt, rg, rty, _ in rows)
        big = max(hits, key=lambda x: x[1]["damage"])[1] if hits else {}
        D[(k(g), "projected" if pr else "unseen", "Sacrifice ready" if "Sacrifice" in ready and alive else "-")] += 1
        print(f"{t:.0f} {tag} {k(g)} by {d['killer_name']} last {last.get('spell')} largest {big.get('spell')} {100*big.get('damage',0)/max(1,big.get('max_hp',1)):.0f} % | first projected {t-pr[0][0]:.1f} s ahead" + f" ({pr[0][1]['drivers'][:70]})" if pr else f"{t:.0f} {tag} {k(g)} by {d['killer_name']} last {last.get('spell')} | not projected", "| paladin", "alive" if alive else "dead", "| ready", ",".join(ready))
    print("sum:", dict(D))
