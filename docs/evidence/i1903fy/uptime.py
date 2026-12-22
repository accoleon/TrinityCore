"""uptime.py: in the stands of lib.py, per bin of creatures alive: share of the creature-seconds with the player's periodic effect (a tick follows
within 2.5 s), share of the stand with each buff (ours: the auras Bot.EventLog.TrackedAuras writes), and the resource at the player's casts."""
import bisect, json, sqlite3, sys
from lib import *
BLEED = {"Feral": {1079: "Rip", 155722: "Rake", 405233: "Thrash", 391356: "Tear", 441812: "Dreadful Wound"}, "Outlaw": {2818: "Deadly Poison"}}
BUFF = {"Feral": {5217: "Tiger's Fury", 102543: "Incarnation", 106951: "Berserk", 391882: "Apex Predator", 145152: "Bloodtalons", 135700: "Clearcasting", 1271545: "Warding Incense", 2825: "Bloodlust"},
        "Outlaw": {13877: "Blade Flurry", 13750: "Adrenaline Rush", 315496: "Slice and Dice", 315341: "Between the Eyes", 195627: "Opportunity", 193316: "Roll the Bones", 1271545: "Warding Incense", 2825: "Bloodlust"}}
spec = sys.argv[1]
UNTRACKED = {106951, 145152, 315496, 193316}
def our_buffs():
    """{party label: buff events} from the metrics rows of the unpacked archives in /tmp/fp (../i1903fp/README.md)"""
    import pack_lib as L; out = {}
    for k in L.ARCH:
        c = sqlite3.connect(f"file:/tmp/fp/{k[:2]}.sqlite?mode=ro&immutable=1", uri=True)
        for s in L.ours(k):
            g = [g for g, m in s.guids.items() if m["spec"] == FULL[spec]]
            if g: out[k, s.label] = [((t - s.start) / 1000, p["what"], p["spell"], 0) for t, p in ((t, json.loads(p)) for t, p in c.execute("select t, payload from event where guid=? and run_id=? and feature='metrics' and type='aura' order by t", (g[0], s.run)))]
    return out
def spans(ev):
    on, out = {}, defaultdict(list)
    for t, ty, a, *_ in sorted(ev, key=lambda e: e[0]):
        if "remove" in ty and "stack" not in ty:
            out[a].append((on.pop(a, 0 if a not in out else t), t))
        elif a not in on: on[a] = t
    for a, t in on.items(): out[a].append((t, 1e9))
    return out
OB = {}
for nm, rs in (("refs", ref_runs(spec)), ("ours", our_runs(spec))):
    B, U, N, E = defaultdict(lambda: [0, 0]), defaultdict(list), defaultdict(int), defaultdict(list)
    if nm == 'ours': OB = our_buffs()
    for q in rs:
        if not q.ref: q.buffs = OB[q.arch, q.label]
        tick = defaultdict(list)
        for x in q.dmg:
            if x[1] in BLEED[spec]: tick[x[1], x[3]].append(x[0])
        for v in tick.values(): v.sort()
        sp = spans(q.buffs)
        for s in stands(q):
            b = bin_of(s.peak); N[b] += 1
            for g, (lo, hi) in s.life.items():
                for j in range(max(0, int(lo) + 1), int(min(hi - 2, s.len - 2))):
                    for a in BLEED[spec]:
                        v = tick.get((a, g), []); i = bisect.bisect(v, s.S + j); B[b, a][0] += 1; B[b, a][1] += i < len(v) and v[i] <= s.S + j + 2.5
            for a in BUFF[spec]:
                U[b, a].append(sum(max(0, min(y, s.S + s.len) - max(x, s.S)) for x, y in sp.get(a, ())) / s.len)
            for c in s.casts:
                if 3 in c[2]: E[b].append(c[2][3][0] / max(1, c[2][3][1]))
    print(nm, "stands", dict(N))
    for a, n in BLEED[spec].items(): print(f"  {n:16}", {b: round(B[b, a][1] / max(1, B[b, a][0]), 2) for b in BINS})
    for a, n in BUFF[spec].items():
        if q.ref or a not in UNTRACKED: print(f"  {n:16} mean uptime", {b: round(sum(U[b, a]) / max(1, len(U[b, a])), 2) for b in BINS})
    if q.ref: print("  energy at a cast, share of the maximum: median, share of casts at 90 percent and more", {b: (round(med(E[b]), 2), round(sum(x >= .9 for x in E[b]) / max(1, len(E[b])), 2)) for b in BINS})
