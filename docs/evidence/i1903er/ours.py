"""Our length and tick count of the same spells, from bots-events archives. Usage: ours.py ARCHIVE.sqlite..."""
import collections, json, sqlite3, statistics as st, sys
S = {446035: ("Bladestorm", {50622}, 6000, 1000), 322729: ("Spinning Crane Kick (BrM)", {107270}, 1500, 500), 51690: ("Killing Spree", {57841}, 5000, 500)}
q = lambda v, p: sorted(v)[min(len(v) - 1, int(p * len(v)))]
for a in sys.argv[1:]:
    d = sqlite3.connect(a); print("==", a.rsplit("/", 1)[-1])
    ev = collections.defaultdict(lambda: collections.defaultdict(list))
    want = {i for _, ids, _, _ in S.values() for i in ids}
    for g, t, p in d.execute("select guid,t,payload from event where subsystem='Combat' and feature='damage' and type='done' order by t"):
        i = json.loads(p).get("spell")
        if i in want: ev[i][g].append(t)
    for sp, (name, ids, dur, base) in S.items():
        out = []
        for i in ids:
            for g, ts in ev[i].items():
                run = []
                for t in ts + [1 << 60]:
                    if run and t - run[0] > dur + 900 or run and t - run[-1] > base * 1.3:
                        if len(run) >= 3: out.append((len(run), st.median(b - a for a, b in zip(run, run[1:])), run[-1] - run[0]))
                        run = []
                    if not run or t - run[-1] > base * .3: run.append(t)
        if out: print(f"{name:26} casts {len(out):4} ticks {collections.Counter(o[0] for o in out).most_common(6)} period p50 {q([o[1] for o in out], .5):.0f} span p50 {q([o[2] for o in out], .5):.0f} span/period p50 {q([o[2] / o[1] for o in out], .5):.2f}")
