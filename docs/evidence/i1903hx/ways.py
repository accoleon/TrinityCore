"""ways.py BUILDER [old]: the ways of the Den of Nalorakk's route pulls as the pull walk searches them (ways.cpp: BotPullApproach::Round on the server's navmesh), offline.
Spawns and route: ../i1903ht. A creature's noticing distance is 16.5 yd between centres. Standing creatures only; the start is the centre of the pull before.
In the way: later pulls and creatures off the route, less those that come with the pull's own (within 10 yd of one, or its formation).
Columns: yards walked with the margin, `-` none; microseconds of the search on this host at nice 19 (best of three)."""
import csv, math, subprocess, sys, collections as C
from pathlib import Path
H = Path(__file__).parent; D = H.parent / "i1903ht"
BUILDER = sys.argv[1]; OLD = "old" in sys.argv[2:]
AGGRO, LINK, FLOOR, SEARCH = 16.5, 10.0, 10.0, 40.0
ENTRANCE = (4410.67, -4919.94, 18.71)
KEYSTONE = {int(l) for l in open(H / "spawns-keystone.txt")}   # creature.spawnDifficulties holds 8; ../i1903ht's reader did not ask
spawns = {int(r["guid"]): r for r in csv.DictReader(open(D / "map2825-spawns.tsv"), delimiter="\t") if int(r["guid"]) in KEYSTONE}
pos = lambda g: tuple(float(spawns[g][k]) for k in ("position_x", "position_y", "position_z"))
lead = lambda g: int(spawns[g]["COALESCE(cf.leaderGUID,0)"])
def walks(g):
    l = spawns.get(lead(g), spawns[g]); return l["COALESCE(ca.PathId,0)"] != "0" and l["MovementType"] == "2"
hostile = [g for g, r in spawns.items() if r["faction"] in ("14", "16")]
static = [g for g in hostile if not walks(g)]
pulls = C.defaultdict(list)
for r in csv.DictReader(open(D / "route-pulls.tsv"), delimiter="\t"):
    if r["difficulty_id"] == "8" and int(r["spawn_id"]) in spawns: pulls[int(r["pull"])].append(int(r["spawn_id"]))
pull_of = {g: p for p, v in pulls.items() for g in v}
centre = lambda v: tuple(sum(pos(g)[i] for g in v) / len(v) for i in range(3))
def comes(pack):
    out = set(pack)
    while True:
        more = {g for g in static if g not in out and any(math.dist(pos(g), pos(o)) <= LINK or (lead(g) and lead(g) == lead(o)) for o in out if o in spawns)}
        if not more: return out
        out |= more
def threats(start, goal, waiting):
    cx, cy = (start[0] + goal[0]) / 2, (start[1] + goal[1]) / 2; reach = math.dist(start[:2], goal[:2]) / 2 + SEARCH
    lo, hi = min(start[2], goal[2]) - FLOOR, max(start[2], goal[2]) + FLOOR
    return [g for g in waiting if math.dist(pos(g)[:2], (cx, cy)) <= reach and lo <= pos(g)[2] <= hi]
def ask(lines):
    r = subprocess.run(["docker", "exec", "-i", BUILDER, "nice", "-n", "19", "/build/hx/ways", "/build/hc/data", "2825"], input="\n".join(lines) + "\n", capture_output=True, text=True)
    out = []
    for l in r.stdout.splitlines():
        f = l.split(" ")
        out.append(dict(found=f[0] == "1", yd=float(f[1]), steps=int(f[2]), us=int(f[3]), through=[int(i) for i in f[4].strip("-").split(",") if i], way=[tuple(map(float, w.split(":"))) for w in l.split("|")[0].split(" ")[5:] if w], legs=l.split("|")[1].split() if "|" in l else None))
    assert len(out) == len(lines), r.stderr[-500:]
    return out
def line(mode, reach, margin, spare, inside, start, goal, th):
    return " ".join(map(str, [mode, reach, margin, spare, inside, *start, *goal, len(th)] + [v for g in th for v in (*pos(g)[:2], AGGRO)]))
name = lambda g: f"{spawns[g]['id']} {str(g)[-3:]} (pull {pull_of.get(g, '-')})"
if __name__ == "__main__":
    MARGINS = [7, 5, 2, 1]; REACH = AGGRO - 1.0
    jobs, order = [], sorted(pulls); prev = ENTRANCE
    for p in order:
        own = comes(pulls[p]); waiting = [g for g in static if g not in own and pull_of.get(g, 99) > p]
        goal = pos(min(pulls[p], key=lambda g: math.dist(pos(g), prev))); th = threats(prev, goal, waiting)
        jobs.append((p, prev, goal, th)); prev = centre(pulls[p])
    def table(title, mode, reach, margins):
        L = [line(mode, reach, m, 0.75, 0, s, g, t) for p, s, g, t in jobs for m in margins] + [line(mode, REACH if mode == "new" else 0, min(margins), 0, 6, s, g, t) for p, s, g, t in jobs]
        R = ask(L); k = len(margins); print(f"\n== {title}\npull | creatures looked at | " + " | ".join(f"+{m}" for m in margins) + " | creatures the cheapest way wakes (+%s) | its us" % min(margins))
        for i, (p, s, g, t) in enumerate(jobs):
            c = R[i * k:i * k + k]; th = R[len(jobs) * k + i]
            print(f"{p:4} | {len(t):2} | " + " | ".join((f"{r['yd']:.0f}" if r["found"] else "-") + f" ({r['us']} us)" for r in c) + " | " + (", ".join(name(t[j]) for j in th["through"]) if not all(r["found"] for r in c) else "") + f" | {th['us']}")
        us = [r["us"] for r in R]; print(f"worst {max(us)} us, worst with no way {max([r['us'] for r in R[:len(jobs)*k] if not r['found']], default=0)} us")
    print("creatures that would be taken with the ones in the way (their packs):")
    for p, s, g, t in jobs:
        r = ask([line("new", REACH, 2, 0.75, 0, s, g, t), line("new", REACH, 1, 0.75, 0, s, g, t), line("new", REACH, 1, 0, 6, s, g, t)])
        if not r[0]["found"] and not r[1]["found"]: print(f"  pull {p}:", ", ".join(name(x) for x in sorted(comes([t[j] for j in r[2]["through"]]))) if r[2]["through"] else "no floor leads there (a drop or a gap of the navmesh)")
    if OLD: table("before: the search to the creature's own place", "old", 0, [7, 2])
    table("to the creature's own place", "new", 0, MARGINS)
    table(f"to within {REACH} yd of the creature, in its sight", "new", REACH, MARGINS)
