"""Deaths of the four members other than the tank on The Hoardmonger, over every recorded +24 pull: who dies first, what the last 10 s held, which defensives
were ready, and each member's health, standing reductions and healing.   usage: deaths.py DB[:RUNS] ...   (reads ../i1903ev/hoardlib.py)"""
import collections, json, os, statistics as st, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1903ev")); import hoardlib as h
OWN = {"Resto": {108271: ("Astral Shift", 120)}, "Feral": {61336: ("Survival Instincts", 180), 22812: ("Barkskin", 60), 5487: ("Bear Form", 0), 22842: ("Frenzied Regeneration", 36)},
       "Arms": {118038: ("Die by the Sword", 120), 97462: ("Rallying Cry", 180), 386208: ("Defensive Stance", 0)},
       "Outlaw": {31224: ("Cloak of Shadows", 120), 5277: ("Evasion", 120), 1966: ("Feint", 15), 185311: ("Crimson Vial", 30)}}
SPECS = ["Resto", "Feral", "Arms", "Outlaw"]
first, every, alive_s = collections.Counter(), collections.Counter(), collections.Counter()
lost = {s: collections.Counter() for s in SPECS}; killer = {s: collections.Counter() for s in SPECS}; state = {s: collections.defaultdict(collections.Counter) for s in SPECS}
mx = {s: [] for s in SPECS}; factor = {s: collections.defaultdict(list) for s in SPECS}; vers = {s: [] for s in SPECS}; armor = {s: [] for s in SPECS}; lows = {s: [] for s in SPECS}
heal = {s: collections.Counter() for s in SPECS}; stacks = {s: collections.Counter() for s in SPECS}; pulls = 0; when = {s: [] for s in SPECS}; shares = {s: collections.Counter() for s in SPECS}
for arg in sys.argv[1:]:
    con, runs = h.connect(arg)
    for p in h.pulls(con, runs):
        if p["result"] == "kill" or len(p["members"]) < 5: continue
        pulls += 1; order = [(a, g) for a, g, _ in p["deaths"]]; dead = {}
        for a, g in order: dead.setdefault(g, a)
        firstdeath = min(dead.values(), default=(p["end"] - p["start"]) / 1000); stop = p["start"] + firstdeath * 1000 + 60
        notank = [x for x in p["deaths"] if p["members"].get(x[1]) in SPECS]
        for g, s in p["members"].items():
            if s not in SPECS: continue
            alive_s[s] += firstdeath
            for t, x, y, k, d in h.rows(con, g, p["start"], stop, ["Combat.damage.taken"]):
                if d.get("max_hp"): mx[s].append(d["max_hp"]); vers[s].append(d.get("vers_dr", 0)); armor[s].append(d.get("armor", 0))
                ab = h.ability(d["spell"]); shares[s][ab] += d["damage"]
                if (d.get("original") or 0) > 0 and d.get("outcome") in ("normal", "crit"): factor[s][ab].append((d["damage"] + d.get("absorbed", 0)) / d["original"])
            for (sp, am, eff) in con.execute("select json_extract(payload,'$.spell'),json_extract(payload,'$.amount'),json_extract(payload,'$.effective') from event where guid=? and t between ? and ? and subsystem='Combat' and feature='heal' and type='done' and json_extract(payload,'$.target_guid')=?", (g, p["start"], stop, f"Player-1-{g:08X}")): heal[s][sp] += eff
        for n, (at, g, spell) in enumerate(notank):
            s = p["members"][g]; every[s] += 1; when[s].append(at)
            if n == 0: first[s] += 1
            if n: continue
            t = p["start"] + at * 1000; hits = h.rows(con, g, t - 10000, t + 60, ["Combat.damage.taken"]); killer[s][h.ability(spell)] += 1
            for *_, d in hits: lost[s][h.ability(d["spell"])] += d["damage"] / max(d["max_hp"], 1)
            for sid, (name, cd) in OWN[s].items():
                c = [u for (u,) in con.execute("select t from event where guid=? and t between ? and ? and subsystem='Combat' and feature in ('cooldown','rotation') and type in ('cast','cast_verified') and json_extract(payload,'$.spell')=?", (g, t - max(cd, 10) * 1000, t, sid))]
                state[s][name]["used in the last 10 s" if c and t - max(c) < 10000 else "on cooldown" if c and cd else "ready"] += 1
print(f"{pulls} pulls that ended in a wipe; deaths of the four: first {dict(first)}, all {dict(every)}")
for s in SPECS:
    q = first[s] or 1; print(f"== {s}: first death {first[s]}; killing hit {dict(killer[s].most_common())}")
    print("   last 10 s, share of maximum health a first death:", ", ".join(f"{a} {v / q:.0%}" for a, v in lost[s].most_common(6)))
    for n, c in state[s].items(): print(f"   {n}: {dict(c)}")
    print(f"   maximum health median {st.median(mx[s]) / 1e3:.0f}k")
    print(f"   damage taken up to the party's first death {sum(shares[s].values()) / alive_s[s] / 1e3:.0f}k/s: " + ", ".join(f"{a} {v / alive_s[s] / 1e3:.0f}" for a, v in shares[s].most_common(7)))
    print(f"   own effective healing {sum(heal[s].values()) / alive_s[s] / 1e3:.1f}k/s: " + ", ".join(f"{a} {v / alive_s[s] / 1e3:.1f}" for a, v in heal[s].most_common(8)))
