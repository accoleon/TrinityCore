"""radius_ground.py WORK: which ways and stands of the Den of Nalorakk route exist at an aggro radius, offline.
WORK holds map2825-spawns.tsv (the world database's creature rows of map 2825 with formation, path and combat reach) and route-pulls.tsv (bot_dungeon_route_pull of the map).
Heights and sight lines come from the server's vmaps and mmaps (../i1903hc/ground.cpp, built by ../i1903hc/ground.sh in the slice's builder).
A radius is between centres. A cell of a 2 yd grid is taken when an unpulled standing creature is within the radius of it, on its floor and in sight.
Unpulled: the spawns of later route pulls and the hostile spawns off the route. Patrols, neutral and friendly creatures are left out."""
import csv, math, subprocess, sys, collections as C
from pathlib import Path

W = Path(sys.argv[1])
BUILDER = "wow-i1903ht-builder"
STEP, FLOOR, CLIMB, TAG_YD = 2.0, 8.0, 2.0, 30.0
ENTRANCE = (4410.67, -4919.94, 18.71)
# today's 5 yd with both reaches; 15 + the member's reach; the way lane's margin; the pull walk's margin
RADII = [8.5, 16.5, 18.5, 23.5]

def ask(q):
    r = subprocess.run(["docker", "exec", "-i", BUILDER, "/build/hc/ground", "/build/hc/data", "2825"], input="\n".join(q) + "\n", capture_output=True, text=True, check=True)
    return [float(x) for x in r.stdout.split()]

spawns = {r["guid"]: r for r in csv.DictReader(open(W / "map2825-spawns.tsv"), delimiter="\t")}
pos = lambda r: (float(r["position_x"]), float(r["position_y"]), float(r["position_z"]))
PATH, LEADER = "COALESCE(ca.PathId,0)", "COALESCE(cf.leaderGUID,0)"
def walks(r):
    lead = spawns.get(r[LEADER], r)
    return lead[PATH] != "0" and lead["MovementType"] == "2"
hostile = [r for r in spawns.values() if r["faction"] in ("14", "16")]
pulls = C.defaultdict(list)
for r in csv.DictReader(open(W / "route-pulls.tsv"), delimiter="\t"):
    if r["difficulty_id"] == "8" and r["spawn_id"] in spawns:
        pulls[int(r["pull"])].append(r["spawn_id"])
order = sorted(pulls)
pull_of = {g: p for p, v in pulls.items() for g in v}
centre = {p: tuple(sum(pos(spawns[g])[i] for g in v) / len(v) for i in range(3)) for p, v in pulls.items()}

# the walkable cells: the navmesh's height near each spawn's and route's height, within 90 yd of one in the plane
anchors = [pos(r) for r in hostile] + [ENTRANCE] + list(centre.values())
cells = set()
for x, y, _ in anchors:
    for i in range(int((x - 70) // STEP), int((x + 70) // STEP) + 1):
        for j in range(int((y - 70) // STEP), int((y + 70) // STEP) + 1):
            cells.add((i, j))
cells = sorted(cells)
def seeds(i, j):
    zs = sorted({round(a[2] / 8.0) * 8.0 for a in anchors if abs(a[0] - i * STEP) < 90 and abs(a[1] - j * STEP) < 90})
    return zs
jobs = [(i, j, z) for i, j in cells for z in seeds(i, j)]
heights = ask([f"h {i * STEP} {j * STEP} {z}" for i, j, z in jobs])
ground = C.defaultdict(list)
for (i, j, _), h in zip(jobs, heights):
    if h > -900 and all(abs(h - o) > 1.0 for o in ground[(i, j)]):
        ground[(i, j)].append(h)
nodes = [(i, j, h) for (i, j), hs in ground.items() for h in hs]
print(f"cells {len(cells)}, height queries {len(jobs)}, walkable {len(nodes)}")

# for each creature the cells within the largest radius that it sees, with the distance
static = [r for r in hostile if not walks(r)]
pairs = [(r["guid"], n, math.dist((n[0] * STEP, n[1] * STEP), pos(r)[:2])) for r in static for n in nodes
         if abs(n[2] - pos(r)[2]) <= FLOOR and abs(n[0] * STEP - pos(r)[0]) <= RADII[-1] and abs(n[1] * STEP - pos(r)[1]) <= RADII[-1]]
pairs = [p for p in pairs if p[2] <= RADII[-1]]
seen = ask(["s %f %f %f %f %f %f" % (*pos(spawns[g]), n[0] * STEP, n[1] * STEP, n[2]) for g, n, _ in pairs])
reach = C.defaultdict(list)
for (g, n, d), s in zip(pairs, seen):
    if s:
        reach[n].append((d, g))

def neighbours(n):
    i, j, h = n
    for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)):
        for o in ground.get((i + di, j + dj), ()):
            if abs(o - h) <= CLIMB:
                yield (i + di, j + dj, o), STEP * math.hypot(di, dj)

def nearest_node(p):
    return min(nodes, key=lambda n: math.hypot(n[0] * STEP - p[0], n[1] * STEP - p[1]) + 4 * abs(n[2] - p[2]))

def way(start, targets, unpulled, radius):
    """yards walked from start to a cell within TAG_YD of a target, not in an unpulled creature's reach; None without one.
    The creatures that already reach the start are left out."""
    import heapq
    s = nearest_node(start)
    off = {g for d, g in reach.get(s, ()) if d <= radius and g in unpulled}
    block = unpulled - off
    free = lambda n: not any(d <= radius and g in block for d, g in reach.get(n, ()))
    def goal(n):
        return any(math.hypot(n[0] * STEP - t[0], n[1] * STEP - t[1]) <= TAG_YD and abs(n[2] - t[2]) <= 6 for t in targets)
    best, heap = {s: 0.0}, [(0.0, s)]
    while heap:
        yd, n = heapq.heappop(heap)
        if yd > best[n]:
            continue
        if goal(n):
            return yd, off
        for o, step in neighbours(n):
            if yd + step < best.get(o, 1e9) and free(o):
                best[o] = yd + step
                heapq.heappush(heap, (yd + step, o))
    return None, off

print("\n== the way to each route pull: yards walked from the pull before to within 30 yd of it, round every unpulled creature; '-' no way")
print("   (n): creatures that reach the start already, left out of that way")
print("pull | " + " | ".join(f"r{r}" for r in RADII) + " | off route and patrols")
prev = ENTRANCE
for p in order:
    later = {g for q in order if q > p for g in pulls[q]} | {r["guid"] for r in static if r["guid"] not in pull_of}
    later &= {r["guid"] for r in static}
    row = []
    for radius in RADII:
        yd, off = way(prev, [pos(spawns[g]) for g in pulls[p]], later, radius)
        row.append(("-" if yd is None else f"{yd:.0f}") + (f" ({len(off)})" if off else ""))
    pat = sum(walks(spawns[g]) for g in pulls[p])
    print(f"{p:4} | " + " | ".join(row) + f" | {pat} of its {len(pulls[p])} walk")
    prev = centre[p]

# for a way that exists at 8.5 yd and not at a larger radius: the creatures the way that enters the fewest taken yards goes through
def through(start, targets, unpulled, radius):
    import heapq
    s = nearest_node(start)
    block = unpulled - {g for d, g in reach.get(s, ()) if d <= radius}
    in_reach = lambda n: [g for d, g in reach.get(n, ()) if d <= radius and g in block]
    best, heap, back = {s: (0.0, 0.0)}, [((0.0, 0.0), s)], {}
    while heap:
        cost, n = heapq.heappop(heap)
        if cost > best[n]:
            continue
        if any(math.hypot(n[0] * STEP - t[0], n[1] * STEP - t[1]) <= TAG_YD and abs(n[2] - t[2]) <= 6 for t in targets):
            hit = C.Counter()
            while n in back:
                hit.update(in_reach(n))
                n = back[n]
            return hit
        for o, step in neighbours(n):
            new = (cost[0] + (step if in_reach(o) else 0.0), cost[1] + step)
            if new < best.get(o, (1e9, 1e9)):
                best[o], back[o] = new, n
                heapq.heappush(heap, (new, o))
    return None

print("\n== ways lost: pull, radius, the creatures the way with the fewest taken yards passes within the radius of (entry, guid, its pull, steps of 2 yd)")
for radius in RADII[1:]:
    prev = ENTRANCE
    for p in order:
        later = ({g for q in order if q > p for g in pulls[q]} | {r["guid"] for r in static if r["guid"] not in pull_of}) & {r["guid"] for r in static}
        targets = [pos(spawns[g]) for g in pulls[p]]
        if way(prev, targets, later, 8.5)[0] is not None and way(prev, targets, later, radius)[0] is None:
            hit = through(prev, targets, later, radius)
            print(f"pull {p} r{radius}: " + ", ".join(f"{spawns[g]['id']} {g[-3:]} pull {pull_of.get(g, '-')} x{n}" for g, n in hit.most_common()))
        prev = centre[p]

print("\n== stands: unpulled standing creatures within each radius, in sight")
def stand(name, place, drawn):
    n = nearest_node(place)
    unpulled = {r["guid"] for r in static if pull_of.get(r["guid"], 999) not in drawn}
    near = sorted((d, g) for d, g in reach.get(n, ()) if g in unpulled)
    counts = [sum(d <= r for d, g in near) for r in RADII]
    print(f"{name}: ({place[0]:.0f},{place[1]:.0f}) " + " ".join(f"r{r}={c}" for r, c in zip(RADII, counts)) +
          " | " + ", ".join(f"{spawns[g]['id']} {g[-3:]} pull {pull_of.get(g, '-')} {d:.0f} yd" for d, g in near[:6]))
stand("first gather, guide stand (chain 12), pulls 1-4 and 8 drawn", (4303, -5033, 100.3), {1, 2, 3, 4, 8})
stand("first gather, moved stand, pulls 1-4 and 8 drawn", (4313, -5033, 99.2), {1, 2, 3, 4, 8})
stand("first gather, moved stand, pulls 1-3 and 8 drawn (bound 8)", (4313, -5033, 99.2), {1, 2, 3, 8})
stand("route pulls 10-12, last pack (chain 21)", (4130, -5124, 103), set(range(1, 13)))
stand("route pull 16 (chain 51)", (4258, -5450, 75), set(range(1, 18)))
stand("route pull 18 (chain 61)", (4405, -5532, 98), set(range(1, 21)))
stand("route pull 21 (chain 81)", (4518, -5298, 73), set(range(1, 23)))
for p in order:
    stand(f"centre of pull {p}", centre[p], set(range(1, p + 1)))
