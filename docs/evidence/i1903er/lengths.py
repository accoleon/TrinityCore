"""Retail length and tick count of every hasted-duration spell with ticks in the cached Den of Nalorakk logs.
Usage: lengths.py EV.pickle   (the i1903ec extract: RAW-WINDOWS.md there)
Per cast: tick moments of the damage spell between the cast and the next cast; `period` is the median distance of two ticks.
A length that follows haste shows span / period constant while the period varies."""
import collections, pickle, statistics as st, sys
ev = pickle.load(open(sys.argv[1], "rb"))
# spell: (name, ids of its ticks, unhasted duration, unhasted period)
S = {446035: ("Bladestorm", {50622}, 6000, 1000),
     51690: ("Killing Spree", {57841}, 3500, 500), 322729: ("Spinning Crane Kick (BrM)", {107270}, 1500, 500),
     101546: ("Spinning Crane Kick", {107270}, 1500, 500), 113656: ("Fists of Fury", {117418}, 4000, 166),
     198013: ("Eye Beam", {198030}, 2000, 200), 452497: ("Abyssal Gaze", {452499, 452500, 198030}, 2000, 200), 205021: ("Ray of Frost", {205021}, 4000, 500),
     257044: ("Rapid Fire", {257045}, 2000, 333), 5143: ("Arcane Missiles", {7268}, 2500, 625), 47540: ("Penance", {47666}, 2000, 1000),
     473728: ("Void Ray", {473728, 1213649, 1214467}, 3000, 150)}
def pct(v, q): v = sorted(v); return v[min(len(v) - 1, int(q * len(v)))]
print(f"{'spell':28}{'casts':>6} {'ticks: count of casts':40} {'period p10/p50/p90':>20} {'span p50':>9} {'span/period p10/p50/p90':>24} {'buff length/period p10/p50/p90':>31}")
rows = {}
for spell, (name, ids, dur, base) in S.items():
    out = []
    for c, l in ev.items():
        cast = collections.defaultdict(list); tick = collections.defaultdict(list); rem = collections.defaultdict(list)
        for e in l:
            i, s, t = e.get("abilityGameID"), e.get("sourceID"), e["timestamp"]
            if e["type"] == "cast" and i == spell and (not cast[s] or t - cast[s][-1] > 200): cast[s].append(t)
            if e["type"] == "damage" and i in ids: tick[s].append(t)
            if e["type"] == "removebuff" and i == spell: rem[s].append(t)
        for s, cs in cast.items():
            for k, t in enumerate(cs):
                hi = min(t + dur + 700, cs[k + 1] - 1 if k + 1 < len(cs) else 1 << 60); ts = []
                for u in tick[s]:
                    if t - 60 <= u <= hi and (not ts or u - ts[-1] > max(40, base * .3)): ts.append(u)
                if len(ts) < 3: continue
                p = st.median(b - a for a, b in zip(ts, ts[1:]))
                r = next((u - t for u in rem[s] if t < u <= t + dur + 700), None)
                out.append((len(ts), p, ts[-1] - ts[0], r, c, s, t))
    rows[spell] = out
    if not out: print(f"{name:28}{0:6}"); continue
    n = collections.Counter(o[0] for o in out); f = lambda v, d=0: "/".join(f"{pct(v, q):.{d}f}" for q in (.1, .5, .9)) if v else "-"
    print(f"{name:28}{len(out):6} {' '.join(f'{a}:{b}' for a, b in n.most_common(6)):40} {f([o[1] for o in out]):>20} {pct([o[2] for o in out], .5):9} {f([o[2] / o[1] for o in out], 2):>24} {f([o[3] / o[1] for o in out if o[3]], 2):>31}")
print("\nBladestorm casts whose span is not 9, 7, 8 or 5 whole distances within 2 %: a haste change while the aura is up")
for n, p, span, r, c, s, t in rows[446035]:
    if abs(span / p - (n - 1)) > .02 * (n - 1):
        ts = []
        for e in ev[c]:
            if e["type"] == "damage" and e.get("abilityGameID") == 50622 and e.get("sourceID") == s and t - 60 <= e["timestamp"] <= t + 6700 and (not ts or e["timestamp"] - ts[-1] > 300): ts.append(e["timestamp"])
        print(f"  {c} {t} buff {r} strikes at", [u - t for u in ts], "distances", [b - a for a, b in zip(ts, ts[1:])])
