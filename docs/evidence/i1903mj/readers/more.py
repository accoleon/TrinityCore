"""more.py PICKLES: tables that need more than a count: gathers as projected and as they went, the draw, the two Spirits, effigies and Insatiable Hunger, the shelter, route points, forced pulls, waits before pulls."""
import sys, json, math, collections as C, statistics as st
import mj, keys, ref
L = list(mj.load(sys.argv[1])); B = {P["s"]: keys.build(P) for P in L}; tag = lambda P: f"{P['s']}+{P['lv']}"; med = lambda v: round(st.median(v), 2) if v else None
def gathers():
    print("## gathers: decision, projection and outcome (deaths from the decision to 5 s after the pack's outcome row)"); R = []
    for P in L:
        ev = P["ev"]; dec = [e for e in ev if e[2] == "pull" and e[3] == "capacity" and e[4].get("result") == "decide"]; out = [e for e in ev if e[2] == "pull" and e[3] == "capacity" and e[4].get("result") == "outcome"]
        for i, e in enumerate(dec):
            d = e[4]; o = next((x for x in out if x[4].get("chain") == d["chain"] and x[4].get("seq") == d["seq"]), None); z = min(x for x in (o[0] + 5 if o else 1e9, dec[i + 1][0] if i + 1 < len(dec) else 1e9, B[P["s"]]["end"]))
            n = [(round(t - e[0]), P["mem"][g]) for t, g in B[P["s"]]["died"] if e[0] <= t <= z]; w = any(e[0] <= x <= z + 20 for x in B[P["s"]]["wipes"])
            R.append((P, d["proj_death_chance"], d["forced"], len(n), w)); print(f"{tag(P)} {e[0]:.0f}s pulls {d['route_pulls']} {d['chosen']}+{d['beside']} chance {d['proj_death_chance']:.2f}{' FORCED' if d['forced'] else ''} kill {d['proj_kill_s']:.0f} draw {d['proj_draw_s']:.0f} | {o[4]['outcome'] if o else 'open'} fight {o[4].get('fight_s', 0) if o else 0:.0f} draw {o[4].get('draw_s') if o else None} tank min {o[4].get('tank_min_pct', 0) if o else 0:.0f}% | deaths {n}{' WIPE' if w else ''} | refused {d['refused'][:150]}{' | PATROLS ' + str(d['patrols']) if d.get('patrols') not in ('', None) else ''}")
    for a, b in ((0, .1), (.1, .2), (.2, .3), (.3, .4001), (.4001, 1.01)):
        for lv in (20, 24):
            q = [r for r in R if a <= r[1] < b and r[0]["lv"] == lv]
            if q: print(f"   +{lv} chance {a:.1f}-{b:.1f}: {len(q)} gathers, expected with a death {sum(r[1] for r in q):.1f}, with a death {sum(r[3] > 0 for r in q)}, deaths {sum(r[3] for r in q)}, wipes {sum(r[4] for r in q)}, forced {sum(bool(r[2]) for r in q)}")
def draw():
    print("\n## the draw (chain begin to its stand row): dealers' damage a second in it, share of it on creatures the tank had struck, deaths and holds in it")
    for P in L:
        ev = P["ev"]; tk = next(g for g in P["mem"] if mj.role(P["mem"][g]) == "tank"); beg = {}; S = []
        for e in ev:
            if e[2] == "pull" and e[3] == "chain" and e[1] == tk:
                if e[4].get("result") == "begin": beg.setdefault(e[4]["chain"], e[0])
                if e[4].get("result") == "stand" and e[4]["chain"] in beg: S.append((beg.pop(e[4]["chain"]), e[0]))
        hit = {}; first = {}; dm = 0; on = 0; dl = []; sec = sum(b - a for a, b in S)
        for e in ev:
            if e[2] == "damage" and e[3] == "done" and e[4].get("target_entry"):
                if e[1] == tk: hit.setdefault(e[4]["target_guid"], e[0])
                elif mj.role(P["mem"].get(e[1], "Blood")) == "dealer" and any(a <= e[0] < b for a, b in S): dm += e[4]["amount"]; on += e[4]["amount"] if hit.get(e[4]["target_guid"], 1e9) <= e[0] else 0
        H = C.Counter(e[4]["what"] for e in ev if e[2] == "target" and e[3] == "threat_hold" and any(a <= e[0] < b for a, b in S)); D = [P["mem"][g] for t, g in B[P["s"]]["died"] if any(a <= t < b for a, b in S)]
        print(f"{tag(P)} draws {len(S)}, {sec:.0f} s (median {med([b - a for a, b in S])}), dealers {dm / max(1, sec) / 1e3:.0f}k a second, on struck creatures {100 * on / max(1, dm):.0f}%, deaths {D}, holds {dict(H)}")
def spirits():
    print("\n## the Spirits of Hunger 245855: engaged, alive together, effigies 245567 after their Spirit, Insatiable Hunger 1238801")
    for P in L:
        E = {}; K = {}; hun = C.defaultdict(list); last = {}
        for e in P["ev"]:
            d = e[4]
            if e[2] == "pull" and e[3] == "engaged" and d.get("entry") == 245855: E.setdefault(d["guid"], (e[0], d["spawn_id"]))
            if e[2] == "damage" and e[3] == "done" and d.get("target_entry") in (245855, 245567):
                last[d["target_guid"], d["target_entry"]] = e[0]
                if d.get("killed"): K[d["target_guid"]] = e[0]
            if e[2] == "dispel" and d.get("aura") == 1238801: hun[e[3], d.get("why") or d.get("result")].append(e[0])
        v = sorted((t, sp, K.get(g)) for g, (t, sp) in E.items()); two = [(a[1], b[1], round(b[0])) for a in v for b in v if a[0] < b[0] and (a[2] or 1e9) > b[0] and b[0] - a[0] < 200]
        ef = [t for (g, en), t in last.items() if en == 245567]; print(tag(P), "Spirits", [(sp, round(t), round(k) if k else None) for t, sp, k in v], "| two at once", two, "| effigies struck", len(ef), "| Insatiable Hunger", {f"{a}:{b}": len(x) for (a, b), x in hun.items()})
def hungerdeaths():
    print("\n## deaths with maximum health lowered (Insatiable Hunger): maximum health at death over the member's largest in 300 s")
    for P in L:
        for t, g in B[P["s"]]["died"]:
            q = [(e[0], e[4].get("max_hp") or 0) for e in P["ev"] if e[1] == g and e[2] == "damage" and e[3] == "taken" and t - 300 < e[0] <= t + .3]
            if q and q[-1][1] < .9 * max(x[1] for x in q): print(f"   {tag(P)} {t:.0f}s {P['mem'][g]} {q[-1][1] / max(x[1] for x in q):.2f}")
def shelter():
    print("\n## the shelter: at each wind the members sheltered, their melee swings in the first 9 s with a victim"); tot = C.Counter(); sw = []
    for P in L:
        for e in P["ev"]:
            if e[2] == "shelter" and e[3] == "hold":
                r = mj.role(P["mem"].get(e[1], "Arms")); tot[P["lv"], r, bool(e[4].get("sheltered")), e[4].get("why") or ""] += 1
                if P["mem"].get(e[1]) in ("Arms", "Subtlety", "ArmsOld", "Outlaw", "Feral") and e[4].get("fighting"): sw.append(sum(1 for x in P["ev"] if x[1] == e[1] and x[2] == "damage" and x[3] in ("white", "done") and x[4].get("kind") in ("melee", None) and 0 <= x[0] - e[0] <= 9))
    for k, v in sorted(tot.items()): print("  ", k, v)
    print("   melee dealers with a victim: winds", len(sw), "three swings or more", sum(x >= 3 for x in sw))
def route():
    print("\n## route points")
    for P in L:
        o = B[P["s"]]; pl = {r: min(x[0] for x in v) for r, v in o["pulls"].items()}; eng = {}
        for e in P["ev"]:
            if e[2] == "pull" and e[3] == "engaged": eng.setdefault(e[4].get("spawn_id"), (e[0], e[4].get("x"), e[4].get("y")))
        s = [x for x in (11000579, 11000580, 11000585) if x in eng]
        print(tag(P), "pull 7 before 8:", "-" if 7 not in pl or 8 not in pl else pl[7] <= pl[8], "| Keen-Eyed Strikers 11000579/580/585 engaged:", [(x, round(eng[x][0])) for x in s], "| Gatherer 11000594", tuple(round(x) for x in eng[11000594]) if 11000594 in eng and eng[11000594][1] else None, "| Spirit 11000565", round(eng[11000565][0]) if 11000565 in eng else None)
def waits():
    print("\n## out of combat 15 s and longer: place of the tank, how long, dead members, the most frequent rows of the tank")
    for P in L:
        o = B[P["s"]]; tk = next(g for g in P["mem"] if mj.role(P["mem"][g]) == "tank"); F = o["fights"]; g = [(0, F[0][0])] + [(a[1], b[0]) for a, b in zip(F, F[1:])] if F else []
        for a, b in g:
            if b - a < 15: continue
            pos = [(e[5], e[6]) for e in P["ev"] if e[1] == tk and a <= e[0] <= b and e[5]]; k = C.Counter(f"{e[2]}.{e[3]}:{e[4].get('result') or e[4].get('what') or e[4].get('why') or ''}" for e in P["ev"] if e[1] == tk and a <= e[0] <= b and e[2] in ("pull", "run", "wipe", "carry", "gate", "passage", "way", "prep", "recovery", "hold", "travel"))
            w = C.Counter(f"{e[4].get('waiting') or e[4].get('why') or e[4].get('reason')}"[:60] for e in P["ev"] if a <= e[0] <= b and e[3] in ("healer_hold", "wait", "keystone", "ready_wait", "hold_spot"))
            print(f"{tag(P)} {a:.0f}-{b:.0f} ({b - a:.0f} s) tank {tuple(map(round, pos[0])) if pos else None} to {tuple(map(round, pos[-1])) if pos else None}, dead {len({h for t, h in o['died'] if t <= b and t > a - 60})} | {dict(k.most_common(5))} | {dict(w.most_common(2))}")
for f in (gathers, draw, spirits, hungerdeaths, shelter, route, waits): f()
