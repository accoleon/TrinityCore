#!/usr/bin/env python3
"""Replay of Clearcasting 135700 over logged auto-attacks and Shred / Swipe casts: the free casts expected at 7 procs a minute times
Moment of Clarity's 1.3 on the 1.0 s Cat Form weapon (15.2 percent an auto-attack), 15 s, 2 stacks.

  clearcasting.py PKL|DB:RUN[,RUN]     PKL from energy.py extract
one = a cast spends one stack (the retail buff events); all = a cast spends the whole aura (the core before the fix)
"""
import pickle, random, sqlite3, json, statistics as st, sys
import energy as E


def replay(sw, casts, p, every, rng):
    ev = sorted([(t, 0) for t in sw] + [(t, 1) for t in casts]); n = 0; end = -1; free = 0
    for t, k in ev:
        if t > end: n = 0
        if k == 0:
            if rng.random() < p: n = min(2, n + 1); end = t + 15
        elif n:
            free += 1; n = 0 if every else n - 1
    return free


def report(name, windows, seen):
    rng = random.Random(1); sw = sum(len(w[0]) for w in windows); cs = sum(len(w[1]) for w in windows); print(f"\n{name}: {sw} auto-attacks, {cs} Shred + Swipe, free {seen} ({seen / sw:.3f} an auto-attack)")
    for label, every in (("one", False), ("all", True)):
        r = [sum(replay(a, b, .1517, every, rng) for a, b in windows) for _ in range(400)]
        print(f"  replay, a cast spends {label:3s}: {st.mean(r):.0f} +- {st.pstdev(r):.0f} ({st.mean(r) / sw:.3f})")


arg = sys.argv[1]
if ".sqlite" in arg:
    db, _, runs = arg.partition(":"); c = sqlite3.connect(f"file:{db}?mode=ro&immutable=1", uri=True); W = []; seen = 0
    for run in runs.split(","):
        for e, a, b in c.execute("select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207", (run,)).fetchall():
            for g, in c.execute("select guid from encounter_player where encounter=? and spec=103", (e,)).fetchall():
                d = c.execute("select min(t_ms) from encounter_death where encounter=? and guid=?", (e, g)).fetchone()[0]
                w = [t / 1000 for t, in c.execute("select t from event where run_id=? and guid=? and type='white' and t between ? and ?", (run, g, a, min(b, d or b)))]
                W.append([w, [], (a, min(b, d or b))])
    S = E.our_sides(arg); W = [w for w in W if w[2][1] - w[2][0] >= 8000]
    for w, s in zip(W, S):
        w[1] = [x[0] for x in s.casts if x[1] in (E.SHRED, E.SWIPE)]; seen += sum(x[4] for x in s.casts if x[1] in (E.SHRED, E.SWIPE))
    report("ours " + runs, [w[:2] for w in W], seen)
else:
    P = pickle.load(open(arg, "rb"))
    for k in E.KEYS[:1] + E.KEYS[1:2] + E.KEYS[3:4] + E.KEYS[5:7]:
        s = E.ref_side(P[k], k[2]); b = [x for x in s.casts if x[1] in (E.SHRED, E.SWIPE)]
        sw = sorted({e["timestamp"] / 1000 for e in P[k] if e["type"] == "damage" and e.get("abilityGameID") == 1 and e.get("sourceID") == k[2]})
        report(f"{k[0]}#{k[1]} {E.LEVEL.get(k[0], 'raid finder')}", [(sw, [x[0] for x in b])], sum(x[4] for x in b))
