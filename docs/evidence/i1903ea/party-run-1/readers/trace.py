#!/usr/bin/env python3
"""trace.py DB RUN: the rows of the party plan that have no reader of their own, straight from the telemetry of one key level
(a database that holds only that level's bots). One line per number; `a/b/c` lists are per party in suffix order."""
import sqlite3, sys, json, collections, statistics as st
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2])
I = {}; names = dict(c.execute("select guid,name from bot")); K = {}
def rows(feature, types, extra=""):
    q = "select t,guid,type,payload from event where run_id=? and feature=? and type in (%s) %s order by t" % (",".join("?" * len(types)), extra)
    for t, g, ty, p in c.execute(q, (R, feature, *types)):
        d = json.loads(p)
        if g is None and I:  # a row without a bot is its instance's party; another key level's is left out
            g = I.get(d.get("instance_id"))
            if g is None: continue
        yield t, g, ty, d
for t, g, ty, d in rows("run", ["keystone"]):
    if d["result"] == "running": K.setdefault(names[g][-2:], t); I.setdefault(d["instance_id"], g)
S = sorted(K); sfx = lambda g: names.get(g, "--")[-2:]
def key(t, g): s = sfx(g); return (t - K[s]) / 1000 if s in K else None
def role(g): return {"V": "tank", "K": "heal", "T": "feral", "S": "outlaw"}.get(names[g][0], "?") if names[g][:3] != "Tre" else "arms"
def per(C): return "/".join(str(C[s]) for s in S)
def show(name, v): print(f"{name:62s} {v}")
def med(v, f="%.1f"): return "-" if not v else (f + " (" + f + "-" + f + ", n %d)") % (st.median(v), min(v), max(v), len(v))
deaths = [(t, g, d) for t, g, _, d in rows("death", ["died"]) if sfx(g) in K]
show("deaths", per(collections.Counter(sfx(g) for _, g, _ in deaths)))
def count(name, feature, types, field, extra=None):
    C = collections.defaultdict(collections.Counter)
    for t, g, ty, d in rows(feature, types):
        if extra and not extra(t, g, d): continue
        C[str(d.get(field)) if field else ty][sfx(g)] += 1
    show(name, "; ".join(f"{k} {sum(v.values())} ({per(v)})" for k, v in sorted(C.items(), key=lambda x: -sum(x[1].values()))[:12]) or "none")
    return C
count("fq,ex leftover results", "pull", ["leftover"], "result")
O = collections.Counter(); O17 = collections.Counter(); W28 = []
ov = []
for t, g, ty, d in rows("pull", ["leftover"]):
    if d["result"] == "overlap": O[sfx(g)] += 1; O17[(sfx(g))] += d.get("route_pull", 0) >= 17; ov.append((sfx(g), t))
    if d["result"] == "walk_on" and abs(d.get("within_s", 0) - 8.7) < .2: W28.append((sfx(g), d.get("route_pull")))
show("fq overlap with route_pull >= 17", per(O17)); show("fq walk_on within 8.7 s (Nanea)", W28 or "none")
show("ex deaths within 30 s of an overlap row / of joined", "%d / %d" % tuple(sum(any(s == sfx(g) and 0 <= t - a < 30000 for s, a in L) for t, g, _ in deaths) for L in (ov, [(sfx(g), t) for t, g, _, d in rows("pull", ["leftover"]) if d["result"] == "joined"])))
count("fq walks: move_ability why=travel, by result", "encounter", ["move_ability"], "result", lambda t, g, d: d.get("why") == "travel")
count("   travel move_ability ok by role", "encounter", ["move_ability"], "name", lambda t, g, d: d.get("why") == "travel" and d.get("result") == "ok")
dash = [(sfx(g), t) for t, g, _, d in rows("encounter", ["move_ability"]) if d.get("why") == "travel" and d.get("result") == "ok"]
show("fq pull.add within 5 s of a travel dash", sum(any(s == sfx(g) and 0 <= t - a < 5000 for s, a in dash) for t, g, _, d in rows("pull", ["add"])))
count("fn stop_order spells", "controller", ["stop_order"], "spell"); show("fn kicks_freed total", sum(d.get("kicks_freed", 0) for *_, d in rows("controller", ["stop_order"])))
count("fn interrupts_short", "controller", ["interrupts_short"], "short"); count("fv casters_overrun true, casters", "controller", ["casters_overrun"], "casters", lambda t, g, d: d.get("overrun"))
kk = [d for *_, d in rows("controller", ["order"]) if d.get("kind") == "kick"]; C = collections.Counter(d["state"] for d in kk); show("kick orders by state", dict(C)); show("   expired/cancelled reasons", collections.Counter(d.get("reason") for d in kk if d["state"] in ("expired", "cancelled", "refused", "missed")).most_common(8))
cb = [d for *_, d in rows("rotation", ["cast_refused"])]; show("eh Pummel 6552 refused 215", sum(d.get("spell") == 6552 and d.get("result_id") == 215 for d in cb))
L = collections.defaultdict(list)
for t, g, _, d in rows("controller", ["keystone_lust"]): L[sfx(g)].append((round(key(t, g)), d.get("route_pull"), d.get("at")))
show("ed Bloodlust: key s, route pull, at", {k: v for k, v in sorted(L.items())})
P = collections.defaultdict(list)
for t, g, _, d in rows("consumable", ["used"]):
    s = sfx(g)
    if s in K and d.get("category") not in ("drink", "food"): P[(role(g), d.get("name"))].append(round(key(t, g)))
for (r, n), v in sorted(P.items()): show(f"items used: {r} {n}", " ".join(map(str, sorted(v)[:26])) + f" (n {len(v)})")
count("gate use", "gate", ["use"], "result"); count("ep errands by member", "gate", ["errand"], None); count("gate picks", "gate", ["pick"], None); count("gate done/failed", "gate", ["done", "failed", "open"], None)
E_ = collections.Counter()
for t, g, _, d in rows("gate", ["errand"]): E_[role(g)] += 1
show("ep errands by role", dict(E_))
count("fu gate.called", "gate", ["called"], "result"); count("boon use", "boon", ["use"], "result"); count("ff patrol_pass", "pull", ["patrol_pass"], "result")
wt = [d.get("waited_ms", 0) / 1000 for *_, d in rows("pull", ["patrol_pass"])]; show("ff,fu patrol_pass waited s", med(wt))
eng = collections.defaultdict(set)
for t, g, _, d in rows("pull", ["engaged"]): eng[d.get("spawn_id")].add((sfx(g)))
for s in (11000565, 11000593, 11000504, 11000553, 11000558, 11000566): show(f"parties that engage spawn {s}", len(eng[s]))
show("fu rows with beside_head / stand_patrol_none", "%d / %d" % tuple(c.execute("select sum(payload like '%beside_head%'), sum(payload like '%stand_patrol_none%') from event where run_id=? and feature='pull' and type in ('hold_spot','chain')", (R,)).fetchone()))
for tag, lo, hi in (("before Hoardmonger", 0, 1e9),):
    ch = collections.defaultdict(list)
    for t, g, _, d in rows("pull", ["capacity"]):
        if d.get("result") == "decide" and sfx(g) in K: ch[d["chain"]].append((sfx(g), d["chosen"], d.get("beside"), d.get("casts_begun"), d.get("casts_finished"), d.get("proj_kill_s") or d.get("kill_s")))
    for k in sorted(ch, key=str)[:30]: show(f"decide chain {k}: chosen (beside)", " ".join(f"{x[0]}:{x[1]}({x[2]})" for x in ch[k][:20]))
dec = [d for *_, d in rows("pull", ["capacity"]) if d.get("result") == "outcome"]; big = [d for d in dec if (d.get("creatures") or d.get("chosen") or 0) >= 8]
show("fi outcome rows; of 8+", f"{len(dec)}; {len(big)}"); 
if dec: show("   an outcome row", {k: v for k, v in dec[0].items() if k not in ("group", "instance_id")})
le = [d for *_, d in rows("pull", ["capacity"]) if d.get("result") == "learn"]; show("fi party_heal_limit, curve (last)", (med([d["party_heal_limit"] / 1000 for d in le if d.get("party_heal_limit")]), le[-1].get("curve") if le else None))
count("fk,ff carry results", "pull", ["carry"], "result")
count("cooldown_plan what", "controller", ["cooldown_plan"], "what"); count("ey cooldown_plan driver", "controller", ["cooldown_plan"], "driver")
fr = collections.Counter((d.get("driver"), d.get("what")) for *_, d in rows("controller", ["cooldown_plan"])); show("ew,ey cooldown_plan driver/what", fr.most_common(12))
count("ey defensive_hit driver", "controller", ["defensive_hit"], "driver_spell"); show("   defensive_hit died / of them no_defensive false", (sum(d.get("died", False) for *_, d in rows("controller", ["defensive_hit"])), sum(d.get("died", False) and not d.get("no_defensive") for *_, d in rows("controller", ["defensive_hit"]))))
count("ft defensive orders by spell", "controller", ["order"], "spell", lambda t, g, d: d.get("kind") == "defensive" and d.get("state") == "issued")
count("fp burst_schedule", "controller", ["burst_schedule"], "result"); count("fp threat_hold", "target", ["threat_hold"], "what")
count("eu target reasons", "target", ["assist"], "what", None) if 0 else None
A = collections.Counter()
for t, g, _, d in rows("target", ["assist"]):
    for w in ("most health", "chain_most_health", "pack_most_health", "lethal"):
        if w in d.get("reason", "") or w == d.get("what"): A[w] += 1
show("eu,fi assist rows naming most health / lethal", dict(A)); count("stand_focus", "controller", ["stand_focus"], "reason")
count("fe tank_at rows", "encounter", ["stand"], "kind")
X = [(d.get("spell"), role(g)) for *_, g, _, d in [(t, g, ty, d) for t, g, ty, d in rows("rotation", ["cast_verified", "cast_unverified"])]]
want = {2908: "Soothe", 5938: "Shiv", 115203: "Fortifying Brew", 97462: "Rallying Cry", 22842: "Frenzied Regeneration", 5487: "Bear Form", 22812: "Barkskin", 61336: "Survival Instincts", 31224: "Cloak of Shadows", 1966: "Feint", 5277: "Evasion", 118038: "Die by the Sword", 23920: "Spell Reflection", 108271: "Astral Shift", 98008: "Spirit Link Totem", 108280: "Healing Tide Totem", 114052: "Ascendance", 322109: "Touch of Death", 119381: "Leg Sweep", 20484: "Rebirth", 391528: "Convoke", 378081: "Nature's Swiftness", 73685: "Unleash Life", 107574: "Avatar", 102543: "Incarnation", 13750: "Adrenaline Rush", 227847: "Bladestorm", 51505: "Lava Burst"}
V = {k: collections.Counter() for k in ("cast_verified", "cast_unverified")}
for t, g, ty, d in rows("rotation", ["cast_verified", "cast_unverified"]):
    if sfx(g) in K: V[ty][d.get("spell")] += 1
show("casts verified/unverified", "; ".join(f"{n} {V['cast_verified'][s]}/{V['cast_unverified'][s]}" for s, n in want.items()))
count("dispels cast by spell", "dispel", ["cast"], "spell"); count("dispels ended why", "dispel", ["ended"], "why")
cur = [d["age_ms"] / 1000 for *_, d in rows("dispel", ["ended"]) if d.get("why") == "dispel" and d.get("aura") == 1238801]; show("ef age of a dispelled curse s", med(cur))
to = [(d.get("order"), d) for *_, d in []]
count("i1918e recovery calls", "recovery", ["call"], "call"); count("i1918e revived how", "death", ["revived"], "how"); count("i1918e relocated why", "recovery", ["relocated"], "why")
wh = [d.get("since_wipe_s") for *_, d in rows("recovery", ["wipe_hold_end"]) if d.get("since_wipe_s") is not None]; show("i1918e wipe_hold_end since_wipe_s", med(wh))
rv = {}; again = 0
for t, g, _, d in rows("death", ["revived"]):
    if d.get("how") == "dungeon_entrance": rv[g] = t
quick = collections.Counter()
lastrev = collections.defaultdict(list)
for t, g, _, d in rows("death", ["revived"]):
    lastrev[g].append((t, d.get("how")))
for t, g, d in deaths:
    p = [x for x in lastrev[g] if x[0] <= t]
    if p and t - p[-1][0] < 15000: quick[(sfx(g))] += 1
show("deaths within 15 s of the same member's revival", per(quick) + f" of {len(deaths)}")
count("shelter.target", "shelter", ["target"], "result"); count("prepull", "pull", ["prepull"], "result"); count("fa,healer_hold", "pull", ["healer_hold"], "result")
co = collections.Counter()
for t, g, _, d in rows("run", ["keystone_complete"]): show(f"complete {sfx(g)} at {key(t,g):.0f}", {k: v for k, v in d.items() if k not in ("group", "instance_id")})
I.clear(); u = [d for *_, d in rows("heal", ["learn_cast"])]; show("fm learn_cast unreduced > total / all", "%d / %d" % (sum(d["unreduced"] > d["total"] * 1.01 for d in u), len(u)))
