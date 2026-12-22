#!/usr/bin/env python3
"""Energy budget of a Feral druid from Warcraft Logs readings and from our bots' cast rows.

  energy.py extract PKL                 collect the cached Feral players' events from the Warcraft Logs cache into PKL
  energy.py procs PKL                   Clearcasting and Apex Predator's Craving of every cached player
  energy.py steps PKL|DB:RUN[,RUN]      Energy change from one cast to the next, by the first cast (regeneration, refunds, real costs)
  energy.py budget PKL|DB:RUN[,RUN]     the budget outside and inside Incarnation: The Hoardmonger for DB, the boss-only seconds for PKL

PKL steps and budget read reference 26582959 (Rq8vjW6TXLaMwYPA#1) unless --all (the other players' budgets are their whole fight). DB = a bots-events .sqlite; only cast rows with
`power_before` are read. Clean interval: neither end at the cap, no Tiger's Fury inside.
"""
import collections, glob, gzip, json, math, os, pickle, re, sqlite3, statistics as st, sys

CACHE = "/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"
REF = ("Rq8vjW6TXLaMwYPA", 1, 2)
KEYS = [REF, ("PfMdhJbxkW6TZc79", 3, 2), ("mA2MzHGwb9pFTZKC", 1, 2), ("1cDn3VtAzHCmgJGw", 4, 102), ("TA6WaHcbQm1gdvMz", 8, 231),
        ("4FPYv9xTKHgcLfrM", 2, 16), ("4FPYv9xTKHgcLfrM", 2, 6), ("wTphFz8tbfyBRdLg", 33, 1499), ("m29XzjhbKJ6FMALr", 14, 471),
        ("9jXMR2nTZcqfwVrv", 2, 17)]
LEVEL = {"Rq8vjW6TXLaMwYPA": "Den +24", "PfMdhJbxkW6TZc79": "Den +17", "mA2MzHGwb9pFTZKC": "Den +14 (no Clearcasting talent)",
         "1cDn3VtAzHCmgJGw": "Den +7"}
SHRED, SWIPE, RAKE, BITE, RAVAGE, RIP, WRATH, FRENZY, FRANTIC = 5221, 106785, 1822, 22568, 441591, 1079, 285381, 274837, 1243807
TF, INC, CC, APEX = 5217, 102543, 135700, 391882
COST = {SHRED: 40, SWIPE: 35, RAKE: 35, BITE: 25, RAVAGE: 25, RIP: 20, WRATH: 25, FRENZY: 25, FRANTIC: 25}
NAME = {SHRED: "Shred", SWIPE: "Swipe", RAKE: "Rake", BITE: "Ferocious Bite", RAVAGE: "Ravage", RIP: "Rip", WRATH: "Primal Wrath",
        FRENZY: "Feral Frenzy", FRANTIC: "Frantic Frenzy"}
BITES, FINISH, BUILD = {BITE, RAVAGE}, {BITE, RAVAGE, RIP, WRATH}, {SHRED, SWIPE, RAKE}
GCD = set(COST) | {2782, 1126, 768}


def extract(out):
    codes = {k[0] for k in KEYS}; E = {k: {} for k in KEYS}
    drop = {"classResources", "x", "y", "facing", "hitPoints", "maxHitPoints", "attackPower", "spellPower", "armor", "absorb", "resourceActor",
            "mapID", "itemLevel", "buffs", "unmitigatedAmount", "versatility", "avoidance", "speed", "leech"}
    for f in glob.glob(CACHE + "/*.json.gz"):
        s = gzip.open(f, "rt").read(); m = re.search(r'code: ?\\?"(\w+)', s[:4000])
        if not m or m.group(1) not in codes: continue
        try: ev = json.loads(s)["data"]["reportData"]["report"]["events"]["data"]
        except (KeyError, TypeError): continue
        for e in ev or []:
            for src in {e.get("sourceID"), e.get("targetID")}:
                k = (m.group(1), e.get("fight"), src)
                if k in E:
                    j = json.dumps({a: b for a, b in e.items() if a not in drop}, sort_keys=True)
                    if j not in E[k] or ("classResources" in e and "classResources" not in E[k][j]): E[k][j] = e
    pickle.dump({k: sorted(v.values(), key=lambda e: e["timestamp"]) for k, v in E.items()}, open(out, "wb"))


class Side:
    """casts [(t s, spell, Energy before, max, free, lost2)], tf / inc windows, gains [(t, amount)] logged besides Tiger's Fury"""
    after_tf = False          # Tiger's Fury's own reading already holds its Energy


def ref_side(L, me):
    s = Side(); s.after_tf = True; C = {}; g = {}
    for e in L:
        t = e["timestamp"] / 1000
        if e["type"] == "cast" and e.get("sourceID") == me:
            r = next((r for r in e.get("classResources") or [] if r["type"] == 3), None); k = (t, e["abilityGameID"])
            if r and e.get("resourceActor") == 1: C[k] = r
        if e["type"] == "resourcechange" and e.get("resourceChangeType") == 3:
            g[(t, e["abilityGameID"])] = e["resourceChange"] - e.get("waste", 0)
    s.casts = [(t, a, r["amount"], r["max"], a in COST and not r.get("cost"), False) for (t, a), r in sorted(C.items())]
    s.tf = [t for t, a, *_ in s.casts if a == TF]
    s.inc = [(t, t + 30) for t, a, *_ in s.casts if a == INC]
    s.gains = [(t, v) for (t, a), v in g.items() if a not in (TF,)]
    s.ok = lambda t: True
    return s


def our_sides(spec):
    db, _, runs = spec.partition(":"); c = sqlite3.connect(f"file:{db}?mode=ro&immutable=1", uri=True); out = []
    for run in runs.split(","):
        for e, a, b in c.execute("select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by id", (run,)).fetchall():
            for g, n in c.execute("select p.guid,p.name from encounter_player p where encounter=? and spec=103", (e,)).fetchall():
                d = c.execute("select min(t_ms) from encounter_death where encounter=? and guid=?", (e, g)).fetchone()[0]
                hi = min(b, d) if d else b
                if hi - a < 8000: continue
                C, A, tg = [], [], collections.defaultdict(set)
                for t, ty, p in c.execute("select t,type,payload from event where run_id=? and guid=? and t between ? and ? and type in "
                                          "('cast_verified','cast_unverified','aura','done')", (run, g, a - 3000, hi + 1500)):
                    p = json.loads(p)
                    if ty == "aura": A.append((t / 1000, p["spell"], p["what"], p.get("stacks") or 1))
                    elif ty == "done":
                        if p.get("target_entry"): tg[t // 2000].add(p["target_entry"])
                    elif p.get("read_ms") and 0 <= (p.get("power_before") if p.get("power_before") is not None else -1) <= 200:
                        C.append(((t - p["read_ms"]) / 1000, p["spell"], p["power_before"]))
                s = Side(); s.tf = [t for t, sp, w, _ in A if sp == TF and w == "apply"]; s.gains = []; s.inc = []
                for t, sp, w, _ in A:
                    if sp == INC and w == "apply": s.inc.append((t, min([x for x, q, v, _ in A if q == INC and v == "remove" and x > t] or [hi / 1000])))
                near = lambda sp, t, k=1: any(q == sp and w == "remove" and abs(x - t) < .15 and stk >= k for x, q, w, stk in A)
                # a stack spent of two writes no row: the aura standing at the cast makes it free
                cc = [(x, min([y for y, q, w, _ in A if q == CC and w == "remove" and y > x] or [hi / 1000])) for x, q, w, _ in A if q == CC and w == "apply"]
                stands = lambda t: any(x < t <= y + .15 for x, y in cc)
                s.casts = [(t, sp, pw, 120, stands(t) if sp in (SHRED, SWIPE) else near(APEX, t) if sp in BITES else False,
                            sp in (SHRED, SWIPE) and near(CC, t, 2)) for t, sp, pw in sorted(C) if a / 1000 <= t <= hi / 1000]
                s.ok = lambda t, tg=tg: tg.get(int(t * 1000 // 2000), {241812}) <= {241812}
                out.append(s)
    return out


def sides(arg, everyone):
    if ".sqlite" in arg: return {"ours": our_sides(arg)}
    P = pickle.load(open(arg, "rb")); out = {}
    for k in KEYS if everyone else [REF]:
        s = ref_side(P[k], k[2])
        if k == REF:
            import boss                          # docs/evidence/i1903ek/boss.py
            boss.SP = boss.mc.Spells(db2=True); w = []
            for b, nm in (("hoard", "The Hoardmonger"), ("sentinel", "Sentinel of Winter"), ("nalorakk", "Nalorakk")):
                ref, T, pl, _ = boss.load_ref("26582959", b)
                lo = next(p for p in ref.record["pulls"] if p.get("wow_encounter_id") == boss.ENC[b])["fight_start_s"] + ref.start_ms / 1000
                w.append((lo, lo + T, {int(d[0] // 2) for x in pl.values() for d in x["dmg"] if d[5] != nm}))
            s.ok = lambda t, w=w: any(a <= t < b and int((t - a) // 2) not in bad for a, b, bad in w)
        out[k] = [s]
    return out


def state(s, t): return any(a <= t < b for a, b in s.inc)


def cost(s, c):
    """the Energy the cast takes: the logged cost by Incarnation's 25 percent, 0 when free (the bite's extra Energy apart)"""
    if c[1] not in COST or c[4]: return 0
    return COST[c[1]] * (0.75 if state(s, c[0]) else 1)


def steps(arg, everyone):
    for k, S in sides(arg, everyone).items():
        R = collections.defaultdict(list)
        for s in S:
            for x, y in zip(s.casts, s.casts[1:]):
                dt = y[0] - x[0]
                if not .7 < dt < 2.6 or y[2] >= y[3] - 1 or x[2] >= x[3] or x[1] not in COST: continue
                if any(x[0] - .06 <= t <= y[0] + .06 for t in s.tf) or any(x[0] - .05 <= t <= y[0] for t, _ in s.gains): continue
                sf = [t for t in s.tf if -.1 < x[0] - t < 8]
                if sf and y[0] - sf[-1] >= 8: continue
                R[(NAME[x[1]], "free" if x[4] else "paid", "Savage Fury" if sf else "", "Incarnation" if state(s, x[0]) else "")].append(
                    y[2] - x[2] - dt * (20.0 if sf else 15.0))
        print(f"\n## {k} {LEVEL.get(k[0], '')}: Energy change to the next cast less 15.0 a second (20.0 in Savage Fury), median")
        for q, v in sorted(R.items()):
            if len(v) >= 5: print(f"{q[0]:15s} {q[1]:5s} {q[2]:12s} {q[3]:12s} n={len(v):3d}  {st.median(v):6.1f}")


def budget(arg, everyone):
    for k, S in sides(arg, everyone).items():
        for inside in (False, True):
            T = lost = gu = cap = 0; n = collections.Counter(); inc = collections.Counter(); low = 0
            for s in S:
                gl = None
                for x, y in zip(s.casts, s.casts[1:]):
                    dt = y[0] - x[0]
                    if x[1] in GCD: gl = x
                    if dt > 8 or state(s, x[0]) != inside or not s.ok(x[0]) or not s.ok(y[0] - .01): continue
                    T += dt
                    c = cost(s, x); ex = 0
                    if x[1] in BITES and (not x[4] or k == "ours"):
                        ex = min(25 if (k == "ours" or not inside) else 19, max(0, x[2] - c))
                    n[(x[1], "free" if x[4] else "paid")] += 1; n["spent"] += c + ex; n["excess"] += ex; n["excess_free"] += ex if x[4] else 0
                    n[("spent", x[1])] += c + ex
                    n["lost2"] += x[5]
                    tf = 50 if any((x[0] < t <= y[0] + .01) if s.after_tf else (x[0] - .06 <= t < y[0] - .06) for t in s.tf) else 0
                    so = 10 if x[1] in FINISH and (not x[4] or k != "ours") else 0
                    tc = sum(v for t, v in s.gains if x[0] < t <= y[0])
                    n["sotf"] += so; n["other"] += tc
                    got = y[2] - x[2] + c + ex; tfn = min(tf, max(0, got - so - tc)) if tf else 0
                    n["tf"] += tfn; n["regen"] += got - so - tc - tfn
                    sf = sum(max(0, min(y[0], t + 8) - max(x[0], t)) for t in s.tf)
                    n["potential"] += 15 * dt + 5 * sf
                    if y[2] >= y[3]: n["cap_s"] += min(dt, max(0, 15 * dt + 5 * sf + so + tf - got) / 15)
                    if y[1] in GCD and gl and gl[0] >= x[0] - 3:
                        w = max(0, y[0] - gl[0] - 1.0) if gl[0] <= x[0] else 0
                        if w > .15: n["wait"] += w; n["wait_low" if y[2] < 60 else "wait_high"] += w
            if T < 20: continue
            m = 60 / T
            print(f"\n## {k} {LEVEL.get(k[0], '') if k != 'ours' else ''} {'inside' if inside else 'outside'} Incarnation, {T:.0f} s")
            print(f"Energy a second: regeneration {n['regen'] / T:.1f} (possible {n['potential'] / T:.1f}), Tiger's Fury {n['tf'] / T:.2f}, Soul of the Forest "
                  f"{n['sotf'] / T:.2f}, Twin Claw {n['other'] / T:.2f}; spent {n['spent'] / T:.1f}, of it extra on bites {n['excess'] / T:.2f} (on free ones {n['excess_free'] / T:.2f})")
            print("spent by: " + ", ".join(f"{NAME[a]} {n[('spent', a)] / T:.1f}" for a in COST if n[("spent", a)]))
            print("casts a minute, paid + free: " + ", ".join(f"{NAME[a]} {n[(a, 'paid')] * m:.1f}+{n[(a, 'free')] * m:.1f}" for a in COST
                  if n[(a, "paid")] + n[(a, "free")]) + f"; Clearcasting stacks lost {n['lost2'] * m:.2f}")
            print(f"seconds a minute: at the cap {n['cap_s'] * m:.1f}; global cooldowns unused {n['wait'] * m:.1f}, of it next cast below 60 Energy {n['wait_low'] * m:.1f}, "
                  f"at 60 or more {n['wait_high'] * m:.1f}")


def procs(arg):
    P = pickle.load(open(arg, "rb")); B = W = 0
    for k in KEYS:
        L, me = P[k], k[2]; s = ref_side(L, me)
        sw = len({e["timestamp"] for e in L if e["type"] == "damage" and e.get("abilityGameID") == 1 and e.get("sourceID") == me})
        b = [c for c in s.casts if c[1] in (SHRED, SWIPE)]; f = [c for c in s.casts if c[1] in BITES]; fb = sum(c[4] for c in b)
        if sw > 100 and fb: B += fb; W += sw
        print(f"{k[0]}#{k[1]} {LEVEL.get(k[0], 'raid finder'):32s} auto-attacks {sw:5d}  Shred+Swipe {len(b):4d} free {fb:4d}"
              f"  a swing {fb / sw if sw else 0:.3f}   bites {len(f):4d} free {sum(c[4] for c in f):4d}")
    print(f"pooled free Shred+Swipe an auto-attack: {B}/{W} = {B / W:.3f} +- {math.sqrt(B) / W:.3f}")


if __name__ == "__main__":
    av = [a for a in sys.argv[1:] if a != "--all"]; everyone = "--all" in sys.argv
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../i1903ek"))
    {"extract": extract, "procs": procs, "steps": lambda a: steps(a, everyone), "budget": lambda a: budget(a, everyone)}[av[0]](av[1])
