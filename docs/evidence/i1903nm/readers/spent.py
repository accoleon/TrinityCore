"""spent.py PICKLES: for each Healing Breeze that no interrupt stopped: per member, the cast its last interrupt had gone to before the Breeze ended when it was not back, how long before the Breeze began, and whether
that Breeze was to be foreseen then: the caster's SmartAI timer runs from its last start (repeat 24-28 s, next check 1.215 s) or, for a first one, from its first strike."""
import sys, os, pickle, collections as C
W = sys.argv[1]; HB = 1297696; CD = {47528: 15, 6552: 15, 57994: 12, 1766: 15, 116705: 15, 93985: 15}; T = C.Counter(); L = []; B = C.Counter()
for fn in sorted(os.listdir(W)):
    P = pickle.load(open(f"{W}/{fn}", "rb")); m = P["mem"]; ev = P["ev"]
    begin = [e for e in ev if e[3] == "enemy_cast_begin" and e[4]["spell"] == HB]; out = [e for e in ev if e[3] == "interrupt_outcome" and e[4]["result"] == "interrupted"]; hit = {e[4]["cast"] for e in out}
    seen = {}
    for e in ev:
        if e[3] == "enemy_cast_begin": seen.setdefault(e[4]["caster_guid"], e[0])
    prev = {}
    for b in begin:
        t, d = b[0], b[4]; g = d["caster_guid"]; p = prev.get(g); prev[g] = t; B["begun"] += 1
        if d["cast_id"] in hit: B["interrupted"] += 1; continue
        for k in out:
            cd = CD.get(k[4]["kick_spell"])
            if cd and k[0] < t + 3.1 and k[0] + cd > t + 3.1 and k[0] < t:
                what = "Breeze" if k[4]["spell"] == HB else "Earth Bolt" if k[4]["spell"] == 1241214 else "other"; known = "timer known" if (p if p else seen[g]) < k[0] else "caster not in the fight yet"
                T[(what, known)] += 1; L.append(t - k[0])
print(dict(B)); print("interrupts away during a Breeze no interrupt stopped, by the cast they had gone to:", {f"{a}, {b}": n for (a, b), n in T.most_common()}); L.sort(); print("seconds from that interrupt to the Breeze's start: median %.1f, p90 %.1f" % (L[len(L) // 2], L[int(len(L) * .9)]))
