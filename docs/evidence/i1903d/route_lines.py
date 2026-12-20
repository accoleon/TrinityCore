#!/usr/bin/env python3
"""The proposed `route` lines of dungeon_guides/den-of-nalorakk.guide from ref_route.py --json.

Route pulls: the paired reference spawns (bosses aside, zero-forces Curious Yearlings included) in first-hit order; a spawn joins the current route pull when it stands within
JOIN_YD of one of its spawns and its first hit is within JOIN_S of the pull's last first hit, else it opens the next one.
Each route pull belongs to the boss whose reference pull follows its first hit (The Hoardmonger 270.0 s, Sentinel of
Winter 918.8 s, Nalorakk 1422.9 s): the line stands before that boss's `kill` line.
Heart of Rage: our spawns there are not retail's (the reference's 4854/-4866 and 4813/-4870 packs hold Beasttamers,
Saberfangs and Totemcallers we spawn at 4695/-4885 and 4618/-4894), so every forces-bearing spawn of the wing is on the
route, in walking order (east), standing in for the reference's 174 forces there.
Linked spawns: a route pull takes every spawn our world brings into its fight - the other members of a route spawn's
creature_formations group (formations-2825.tsv, groupAI 3: members assist each other) and the hostile spawns within
ASSIST_YD of a route spawn (Creature::CallAssistance, CreatureFamilyAssistanceRadius 10 plus both combat reaches),
transitively. The reference fought none of them (no reference unit pairs to them): the item 1274 stretch spawns and
their drafted formations link more creatures than retail's packs, so the route carries them and leaves out DROP_PULLS
instead (route pull 12, the reference pull 2 Spirit of Hunger pack at the west Salmon Pool, 37 forces).
Prints the lines, the forces per boss segment and the total against 729."""
import csv, json, math, sys

WEIGHTS = {241869: 28, 245145: 6, 241814: 7, 241872: 9, 241874: 5, 241876: 7, 245146: 25, 241816: 7, 245752: 7,
           244889: 35, 245190: 5, 245143: 5, 245855: 25, 245139: 7, 241911: 7, 241808: 8, 250478: 50, 241813: 5}
BOSSES = {241812, 244100, 246404}
BOSS_PULLS = [(270.0, 241812, "The Hoardmonger"), (918.8, 244100, "Sentinel of Winter"), (1422.9, 246404, "Nalorakk")]
JOIN_YD, JOIN_S = 45.0, 30.0
ASSIST_YD = 12.0
DROP_PULLS = {12}
HEART = lambda s: float(s["x"]) > 4550 and float(s["y"]) > -4950


def main():
    route = json.load(open(sys.argv[1]))
    formations = {}
    for r in csv.DictReader(open(sys.argv[3]), delimiter="\t"):
        formations.setdefault(int(r["leaderGUID"]), set()).update({int(r["leaderGUID"]), int(r["memberGUID"])})
    group_of = {m: g for g in formations.values() for m in g}
    spawns = {int(s["guid"]): s for s in csv.DictReader(open(sys.argv[2]), delimiter="\t")
              if set(s["spawnDifficulties"].split(",")) & {"8", "23"}}
    hits = sorted((u for p in route["pulls"] for u in p["units"] if u.get("spawn") and u["entry"] not in BOSSES
                   and not HEART(spawns[u["spawn"]])), key=lambda u: u["first_s"])
    pulls = []
    for u in hits:
        s = spawns[u["spawn"]]
        cur = pulls[-1] if pulls else None
        near = cur and any(math.hypot(float(s["x"]) - float(spawns[o["spawn"]]["x"]),
                                      float(s["y"]) - float(spawns[o["spawn"]]["y"])) <= JOIN_YD for o in cur)
        if cur and near and u["first_s"] - cur[-1]["first_s"] <= JOIN_S:
            cur.append(u)
        else:
            pulls.append([u])
    heart = sorted((sp for sp, s in spawns.items() if HEART(s) and int(s["id"]) in WEIGHTS and int(s["id"]) not in BOSSES), key=lambda sp: float(spawns[sp]["x"]))
    heart_pulls, cur = [], []
    for sp in heart:   # Heart of Rage in walking order, one route pull per 45 yd cluster
        if cur and min(math.hypot(float(spawns[sp]["x"]) - float(spawns[o]["x"]), float(spawns[sp]["y"]) - float(spawns[o]["y"])) for o in cur) > JOIN_YD:
            heart_pulls.append(cur)
            cur = []
        cur.append(sp)
    if cur:
        heart_pulls.append(cur)

    pulls = [p for i, p in enumerate(pulls, 1) if i not in DROP_PULLS]
    hostile = {sp for sp, s in spawns.items() if int(s["id"]) in WEIGHTS or s["name"] == "Curious Yearling"}
    xy = lambda sp: (float(spawns[sp]["x"]), float(spawns[sp]["y"]))
    taken = {u["spawn"] for p in pulls for u in p} | set(heart)
    linked = {}
    for p in pulls:   # each pull's linked spawns, in route order: the first pull that reaches a spawn takes it
        stack = [u["spawn"] for u in p]
        while stack:
            a = stack.pop()
            near = set(group_of.get(a, ())) | {b for b in hostile if math.dist(xy(a), xy(b)) <= ASSIST_YD}
            for b in sorted(near - taken):
                taken.add(b)
                s = spawns[b]
                p.append({"spawn": b, "entry": int(s["id"]), "name": s["name"], "first_s": p[-1]["first_s"], "linked": True})
                stack.append(b)

    def boss_of(t):
        for at, entry, name in BOSS_PULLS:
            if t < at:
                return entry, name
        return 0, "after Nalorakk"

    out, n, total, seg = [], 0, 0, {}
    for p in pulls:
        n += 1
        entry, name = boss_of(p[0]["first_s"])
        f = sum(WEIGHTS.get(u["entry"], 0) for u in p)
        total += f
        seg[name] = seg.get(name, 0) + f
        names = {}
        for u in p:
            names[u["name"]] = names.get(u["name"], 0) + 1
        hit = [u for u in p if not u.get("linked")]
        linked = len(p) - len(hit)
        out.append((entry, f'route keystone {n} spawn {",".join(str(u["spawn"]) for u in p)} | reference first hit '
                           f'{hit[0]["first_s"]:.0f}-{hit[-1]["first_s"]:.0f} s' + (f' and {linked} linked' if linked else '')
                           + f', {f} forces: ' + ", ".join(f"{k} x{v}" for k, v in sorted(names.items()))))
    for p in heart_pulls:
        n += 1
        f = sum(WEIGHTS[int(spawns[sp]["id"])] for sp in p)
        total += f
        seg["Nalorakk"] = seg.get("Nalorakk", 0) + f
        names = {}
        for sp in p:
            names[spawns[sp]["name"]] = names.get(spawns[sp]["name"], 0) + 1
        out.append((246404, f'route keystone {n} spawn {",".join(map(str, p))} | Heart of Rage stand-in, {f} forces: '
                            + ", ".join(f"{k} x{v}" for k, v in sorted(names.items()))))
    for entry, name in [(e, nm) for _, e, nm in BOSS_PULLS]:
        print(f"# before kill {entry} ({name}): {seg.get(name, 0)} forces")
        for e, line in out:
            if e == entry:
                print(line)
    print(f"# route total {total} of 729 = {100.0 * total / 729:.1f}%; route pulls {n}")


if __name__ == "__main__":
    main()
