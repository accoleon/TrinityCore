"""The patrol 11000565 against the walks and stands of route pulls 10-12, and every route pull's stand against every patrol of the map, with copies of the rules
of BotPatrolRules.h (WalkDelay, StandReach, FirstReach). Flat geometry: no line of sight, no ground height, no other creature's aggro.

usage: python3 stand_replay.py        (patrols.tsv: world.waypoint_path_node; ../i1903dt/{spawns,route}.tsv; ../i1903fi's projection built by its build.sh)"""
import collections, csv, json, math, random, statistics as st, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "i1903fi")); sys.dont_write_bytecode = True
from projlib import HP, project
import sizes as Z
W, AGGRO, AREA = 8.1, 7.5, 18.0      # party's yd/s; aggro 5 yd and both combat reaches; the farthest a recorded area hit woke the patrol from the tank
STAND = 3 + max(8 + AGGRO, 12 + 18)  # StandReach: the tank up to 12 yd short of the stand, area damage 18 yd from the tank
NAME = {241808: "Grizzly", 241809: "Yearling", 245855: "Spirit of Hunger", 241813: "Thornclaw Gatherer"}
paths = collections.OrderedDict()
for r in csv.DictReader(open(HERE / "patrols.tsv"), delimiter="\t"):
    paths.setdefault(int(r["guid"]), []).append((float(r["PositionX"]), float(r["PositionY"]), int(r["Delay"] or 0) / 1000))


class Patrol:
    def __init__(self, nodes, v=2.5):
        self.track = []; t = 0
        for i, (x, y, d) in enumerate(nodes):
            self.track.append((t, x, y)); t += d
            if d: self.track.append((t, x, y))
            n = nodes[(i + 1) % len(nodes)]; t += math.dist((x, y), n[:2]) / v
        self.lap = t; self.track.append((t, *nodes[0][:2]))
    def at(self, t):
        t %= self.lap
        for a, b in zip(self.track, self.track[1:]):
            if t <= b[0]:
                f = (t - a[0]) / (b[0] - a[0]) if b[0] > a[0] else 1
                return a[1] + f * (b[1] - a[1]), a[2] + f * (b[2] - a[2])
        return self.track[-1][1:]
    def reach(self, p, r, t0, a, b):
        t = a
        while t <= b:
            if math.dist(self.at(t0 + t), p) <= r: return t
            t += 1
        return None


P = Patrol(paths[11000565])


def meets(a, b, t0, delay, reach, tail):
    L = math.dist(a, b); t = 0.0
    while t <= delay + (L + tail) / W:
        for back in (0, tail / 2, tail):
            y = min(max((t - delay) * W - back, 0), L) / L
            if math.dist((a[0] + y * (b[0] - a[0]), a[1] + y * (b[1] - a[1])), P.at(t0 + t)) <= reach: return True
        t += .5
    return False


def wait(a, b, t0, reach, tail): return next((d for d in range(21) if not meets(a, b, t0, d, reach, tail)), None)


print(f"patrol 11000565: lap {P.lap:.1f} s with its pauses; a stand keeps {STAND:.0f} yd from a patrol's walk\n")
print("## Walks across its path, over every second of its lap (real contact: 7.5 yd of a member; tail 26 yd as recorded)")
print("| walk | no wait | i1903ff's wait (8 yd, tail 12) | this rule (10.5 yd, real tail) | mean wait | longest |\n|---|---|---|---|---|---|")
WAYS = {"route pull 10 to 11 (4194,-5065)-(4125,-5121)": ((4194, -5065), (4125, -5121)), "to 11's formation (4226,-5063)-(4165,-5153)": ((4226, -5063), (4165, -5153)),
        "after 12 to Salmon Pool 11000458": ((4130, -5115), (4219, -5088))}
T = [i * P.lap / 176 for i in range(176)]; meet = {}
for n, (a, b) in WAYS.items():
    no = [meets(a, b, t, 0, AGGRO, 26) for t in T]
    ff = [meets(a, b, t, wait(a, b, t, 8, 12) or 0, AGGRO, 26) for t in T]
    w = [wait(a, b, t, 10.5, 26) or 0 for t in T]; new = [meets(a, b, t, d, AGGRO, 26) for t, d in zip(T, w)]
    meet[n] = tuple(map(st.mean, (no, ff, new)))
    print(f"| {n} | {st.mean(no):.0%} | {st.mean(ff):.0%} | {st.mean(new):.0%} | {st.mean(w):.1f} s | {max(w)} s |")

print("\n## The stand at the formation 11000608 (patrol within 18 yd of the tank: the area damage reaches it), over every second of its lap")
HEAD = (4164.9, -5152.7)


def beside(place, walks, t0s, a, b, others=(), lo=5, hi=25, lim=STAND):
    """The first ring point no walk comes near; like ClearStandSpot with a watch, without its sight, ground and aggro tests of waiting creatures but `others`."""
    r = lo
    while r <= hi:
        for k in range(12):
            q = (place[0] + r * math.cos(math.pi * k / 6), place[1] + r * math.sin(math.pi * k / 6))
            if all(w.reach(q, lim, t0, a, b) is None for w, t0 in zip(walks, t0s)) and all(math.dist(q, o) > 5 + .5 + 5 + 8 for o in others): return q, r
        r += 5
    return None, None


REC = json.load(open(HERE / "stands.json")); stand = {}
# Each recorded fight's tank: where it stood 5 s in (or at its last second), the place it kept; the ones that lasted.
KEPT = {k: list(v["tank"].values())[min(5, len(v["tank"]) - 1)] for k, v in REC.items() if v["join_s"] > 5}
print("the tank kept, of its spot (4165,-5153): " + ", ".join(f"{k} {p} {math.dist(p, HEAD):.0f} yd short, joined at {REC[k]['join_s']:.0f} s" for k, p in KEPT.items()))
print("| fight | recorded places | a stand 20 yd clear | this rule, 33 yd clear | stand moved for | by | none free |\n|---|---|---|---|---|---|---|")
for f in (30, 45, 60, 90):
    old = [P.reach(p, AREA, t, 0, f) is not None for t in T for p in KEPT.values()]; new = {20: [], STAND: []}; moved = []
    for lim in new:
        for t in T:
            q = HEAD
            if P.reach(HEAD, lim, t, 6, 6 + f) is not None:
                q, r = beside(HEAD, [P], [t], 6, 6 + f, lim=lim)
                if lim == STAND: moved.append(r)
                q = q or HEAD
            new[lim] += [P.reach((p[0] + q[0] - HEAD[0], p[1] + q[1] - HEAD[1]), AREA, t, 6, 6 + f) is not None for p in KEPT.values()]
    stand[f] = (st.mean(old), st.mean(new[STAND])); m = [x for x in moved if x]
    print(f"| {f} s | {st.mean(old):.0%} | {st.mean(new[20]):.0%} | {st.mean(new[STAND]):.0%} | {len(moved) / len(T):.0%} of the seconds | {min(m)}-{max(m)} yd | {len(moved) - len(m)} |")

print("\n## Every route pull's packs against every patrol outside the pull (fight of 60 and 120 s after 6 s, over the patrol's lap)")
print("| route pull | pack head | patrol | nearest yd of its path | stands moved, 60 s | 120 s | moved yd | none free |\n|---|---|---|---|---|---|---|---|")
R = collections.defaultdict(list)
for r in csv.DictReader(open(HERE.parent / "i1903dt" / "route.tsv"), delimiter="\t"):
    if r["map_id"] == "2825": R[int(r["pull"])].append(int(r["spawn_id"]))
walks = {g: Patrol(n) for g, n in paths.items()}; changed = []
for n in sorted(R):
    for pack in Z.packs([i for i in R[n] if i in Z.SP]):
        head = Z.SP[pack[0]][1:]
        for g, w in walks.items():
            if g in R[n] or g in pack or not any(math.dist(w.at(t), w.at(0)) > 10 for t in range(int(w.lap))): continue
            yd = min(math.dist(w.at(t), head) for t in [i * w.lap / 200 for i in range(200)])
            if yd > STAND: continue
            ts = [i * w.lap / 60 for i in range(60)]; h = {f: [t for t in ts if w.reach(head, STAND, t, 6, 6 + f) is not None] for f in (60, 120)}
            spots = [beside(head, [w], [t], 6, 126) for t in h[120]]; ok = [r for q, r in spots if q]
            changed.append(n); print(f"| {n} | {pack[0]} {Z.SP[pack[0]][0]} +{len(pack) - 1} | {g} {NAME.get(Z.SP[g][0], Z.SP[g][0]) if g in Z.SP else ''}{' (route pull ' + ','.join(str(k) for k in R if g in R[k]) + ')' if any(g in R[k] for k in R) else ''} | {yd:.1f} | {len(h[60]) / 60:.0%} | {len(h[120]) / 60:.0%} | {f'{min(ok)}-{max(ok)}' if ok else '-'} | {len(spots) - len(ok)} of {len(spots)} |")

GATHER = (4303.0, -5033.0)
for g in (11000504,):
    w = walks[g]; ts = [i * w.lap / 60 for i in range(60)]; h = [t for t in ts if w.reach(GATHER, STAND, t, 10, 130) is not None]
    sp = [beside(GATHER, [w], [t], 10, 130) for t in h]; ok = [r for q, r in sp if q]
    print(f"the guide's Party stand of chain 12 (4303,-5033) while {g} is left out of the gather: nearest {min(math.dist(w.at(t), GATHER) for t in ts):.1f} yd, moved for {len(h) / 60:.0%}, by {f'{min(ok)}-{max(ok)} yd' if ok else '-'}, none free {len(h) - len(ok)}")
print("\n## The projection of the moved stands' fights: the walk to the stand takes the moved yards longer (median +24 party; healing 204k, 245k, 290k)")
def fight(ids, extra=0, spirit=None, heal=245, more=()):
    tg = []; walk = 0; prev = None
    for p in ids:
        if prev: walk += Z.near(prev, p[0])
        prev = p[0]; tg += [(HP[Z.SP[x][0]], Z.SP[x][0], walk / 8) for x in p]
    if spirit is not None: tg.append((HP[245855], 245855, spirit))
    tg += list(more)
    return project("new", tg, Z.party("new", .40, 1.1), max(12, walk / 8 + 4) + extra / 8, .8e6, .61, False, 1.0, .67, heal * 1e3)
u = {k: [p for n, p in Z.UNITS["10-12"] if n in ns] for k, ns in (("10", (10,)), ("11", (11,)), ("12", (12,)), ("10-12", (10, 11, 12)))}
form = [p for p in u["11"] if 11000608 in p]
fmt = lambda r: f"{r[0]:.0f} s, " + ("all live" if r[1] is None else ("tank" if r[2] == 0 else "a dealer or the healer") + f" at {r[1]:.0f} s")
print("| fight | healing | stand kept, no patrol | stand moved 10 yd | stand kept, the patrol joins at 15 s |\n|---|---|---|---|---|")
for name, ids in (("11's formation", form), ("route pull 11", u["11"]), ("route pull 12", u["12"]), ("route pulls 10-12", u["10-12"])):
    for heal in (204, 245, 290): print(f"| {name} | {heal}k | {fmt(fight(ids, 0, None, heal))} | {fmt(fight(ids, 10, None, heal))} | {fmt(fight(ids, 0, 15, heal))} |")

print("\n## The Berry Bush in the first gathers (Striker of 24.5M health in reach after the seconds given)")
S = lambda s: [(24.5e6, 241816, s, 1)]
print("| fight | healing | without | Striker at 13 s | at 30 s |\n|---|---|---|---|---|")
for name, k in (("route pulls 1-3", (1, 2, 3)), ("1-6", (1, 2, 3, 4, 5, 6)), ("1-8", tuple(range(1, 9)))):
    ids = [p for n, p in Z.UNITS["1-9"] if n in k]
    for heal in (204, 245, 290): print(f"| {name} ({sum(map(len, ids))}) | {heal}k | {fmt(fight(ids, 0, None, heal))} | {fmt(fight(ids, 0, None, heal, S(13)))} | {fmt(fight(ids, 0, None, heal, S(30)))} |")
print(f"| the Striker alone | 245k | - | {fmt(project('new', [(24.5e6, 241816, 0, 1)], Z.party('new', .40, 1.1), 0, .8e6, .61, False, 1.0, .67, 245e3))} | - |")

print("\n## Unplanned engagements of 18 parties and the second of The Hoardmonger's pull")
# A party walks to route pull 11 and to an offering after 12; 6 of 18 pulled the formation alone and fought at its head, 1 of 18 woke it from the stand of 12.
rnd = random.Random(1903); k = list(WAYS); waits = [0, 0, 0]
for n, (a, b) in WAYS.items():
    waits[1] += st.mean(wait(a, b, t, 8, 12) or 0 for t in T) * (1 if "after" in n else .5); waits[2] += st.mean(wait(a, b, t, 10.5, 26) or 0 for t in T) * (1 if "after" in n else .5)
print("| rule | a party engages it | of 18, median (10th-90th) | waits s | The Hoardmonger's pull s | by 638 s |\n|---|---|---|---|---|---|")
for name, i, s in (("before i1903ff", 0, 0), ("i1903ff", 1, 0), ("this branch", 2, 1)):
    a, b, c = (meet[k[j]][i] for j in range(3)); one = 1 - (1 - (a + b) / 2) * (1 - stand[45][s] / 3) * (1 - c) * (1 - (0 if s else 1 / 18))
    n = sorted(sum(rnd.random() < one for _ in range(18)) for _ in range(4000)); more = waits[i] + (3 if s else 0)   # 20 yd longer to the moved stand
    boss = sorted(rnd.triangular(551, 709, 597) + more + (rnd.uniform(8, 50) if rnd.random() < one else 0) for _ in range(20000))
    print(f"| {name} | {one:.0%} | {n[2000]} ({n[400]}-{n[3600]}) | {waits[i]:.1f} | {boss[10000]:.0f} ({boss[2000]:.0f}-{boss[18000]:.0f}) | {sum(x <= 638 for x in boss) / 200:.0f}% |")
print("the second starts from i1903ea's 619 (551-709), drawn as a triangle, plus 8-50 s for an engagement (the projection's rows above), the waits and the longer walk")
