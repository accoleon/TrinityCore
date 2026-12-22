"""wave.py DB RUN LETTER [SECONDS]: one wave of six parties (suffixes LETTERa..LETTERf), each from its key's start until route pull 5 is dead or
SECONDS (360). Prints a column per party, then who woke the creatures outside the plan and at what distance creatures noticed a player.
A creature noticed a player when nobody had damaged it or a creature of its formation before its first Group.pull.engaged row, the gather had not
just drawn it (a pull.chain row of a taunt or a tag does no damage), and no creature that was already fighting (or nearer a member in the same tick) stood within 12 yd of it (a call for help);
the distance is from the creature (the row, written at the controller's next tick) to the nearest living member's last logged place."""
import sqlite3, json, sys, csv, math, bisect, statistics as S, collections as C
from pathlib import Path

db, run, letter = sys.argv[1], int(sys.argv[2]), sys.argv[3]
limit = float(sys.argv[4]) if len(sys.argv) > 4 else 360.0
here = Path(__file__).parent
spawns = {int(r["guid"]): r for r in csv.DictReader(open(here / "map2825-spawns.tsv"), delimiter="\t")}
PULL5 = {int(r["spawn_id"]) for r in csv.DictReader(open(here / "route-pulls.tsv"), delimiter="\t") if r["difficulty_id"] == "8" and r["pull"] == "5"}
formation = lambda s: int(spawns[s]["COALESCE(cf.leaderGUID,0)"]) or s if s in spawns else s

c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = dict(c.execute("select guid,name from bot"))
party_of = {g: n[-2:] for g, n in names.items() if len(n) > 2 and n[-2] == letter and n[-1] in "abcdef"}
role = lambda n: "tank" if n.startswith("Viadok") else "member"
rows = [(t, g, f"{f}.{ty}", x, y, json.loads(p)) for t, g, f, ty, x, y, p in c.execute(
    "select t,guid,feature,type,x,y,payload from event where run_id=? and map=2825 order by t,id", (run,)) if g in party_of]
track = C.defaultdict(list)
for t, g, k, x, y, d in rows:
    if x is not None:
        track[g].append((t, x, y))
times = {g: [r[0] for r in v] for g, v in track.items()}
def place(g, t):
    i = bisect.bisect_right(times[g], t + 200) - 1
    return track[g][i][1:] if i >= 0 and t - times[g][i] <= 1500 else None

out, wakes, noticed = {}, [], []
for s in sorted(set(party_of.values())):
    R = [r for r in rows if party_of[r[1]] == s]
    start = next((r[0] for r in R if r[2] == "run.keystone" and r[5].get("result") == "running"), None)
    if start is None:
        continue
    dead5, end = set(), start + limit * 1000
    for t, g, k, x, y, d in R:
        if k == "pull.kill" and t >= start and d.get("spawn_id") in PULL5:
            dead5.add(d["spawn_id"])
            if dead5 == PULL5:
                end = min(end, t)
                break
    W = [r for r in R if start <= r[0] <= end]
    hits = {}
    for t, g, k, x, y, d in W:
        if k.startswith("damage.") and k != "damage.taken" and d.get("target_guid"):
            hits.setdefault(d["target_guid"], (t, g, d.get("spell")))
    down = {}
    seen, woken, fighting, candidates = set(), set(), [], []
    drawn = [(t, d.get("spawn_id")) for t, g, k, x, y, d in W if k == "pull.chain" and d.get("result") in ("draw", "draw_failed", "tag_cast", "ring")]
    group_hit = {}
    for t, g, k, x, y, d in W:
        if k == "death.died":
            down.setdefault(g, []).append(t)
        if k == "death.revived":
            down.setdefault(g, []).append(-t)
        if k != "pull.engaged" or not d.get("spawn_id"):
            continue
        sp, form = d["spawn_id"], formation(d["spawn_id"])
        first = hits.get(d["guid"])
        struck = first and first[0] <= t + 100
        if struck:
            group_hit[form] = True
        if not d["in_pack"] and d["spawn_id"] not in woken:
            woken.add(sp)
            if struck:
                wakes.append((s, (t - start) / 1000, d["name"], sp, role(names[first[1]]), f"spell {first[2]}"))
            elif group_hit.get(form):
                wakes.append((s, (t - start) / 1000, d["name"], sp, "-", "with its formation"))
            else:
                wakes.append((s, (t - start) / 1000, d["name"], sp, role(d["victim"]), "came near"))
        near = []
        for m, ms in party_of.items():
            if ms != s or m not in times or (down.get(m) and down[m][-1] > 0):
                continue
            p = place(m, t)
            if p:
                near.append((math.hypot(p[0] - d["x"], p[1] - d["y"]), names[m]))
        yd, who = min(near) if near else (999.0, "")
        fighting.append((t, d["x"], d["y"], yd, sp))
        if struck or group_hit.get(form) or form in seen:
            continue
        seen.add(form)
        if near and not any(t - 6000 <= u <= t + 100 and n == sp for u, n in drawn):
            candidates.append((t, d["x"], d["y"], yd, (s, yd, d["name"], sp, role(who), d["in_pack"], spawns.get(sp, {}).get("MovementType") == "2")))
    # a creature beside one already fighting, or beside one of the same tick that stands nearer a member, may have been called
    for t, cx, cy, yd, n in candidates:
        if not any(o[4] != n[3] and math.hypot(o[1] - cx, o[2] - cy) <= 12.0 and (o[0] <= t - 500 or (abs(o[0] - t) < 500 and o[3] < yd)) for o in fighting):
            noticed.append(n)
    rel = lambda t: round((t - start) / 1000, 1)
    chain = [(t, d) for t, g, k, x, y, d in W if k == "pull.chain"]
    row = C.OrderedDict()
    row["window s"] = rel(end)
    row["pull 5 dead"] = "yes" if dead5 == PULL5 else f"no ({len(dead5)}/5)"
    row["creatures engaged"] = len({d["guid"] for t, g, k, x, y, d in W if k == "pull.engaged"})
    row["woken outside the plan"] = len(woken)
    row["gathers: creatures at begin"] = " ".join(str(d["living"]) for t, d in chain if d["result"] == "begin") or "-"
    row["gathers: fighting at stand"] = " ".join(str(d.get("fighting")) for t, d in chain if d["result"] == "stand") or "-"
    row["stands at key s"] = " ".join(f"{rel(t):.0f}" for t, d in chain if d["result"] == "stand") or "-"
    row["gather seconds to stand"] = " ".join(f"{d.get('seconds', 0):.0f}" for t, d in chain if d["result"] == "stand") or "-"
    for res in ("skip", "defer", "stop", "draw_failed", "stand_moved", "stand_patrol_none", "nothing_to_gather"):
        row[f"pull.chain {res}"] = sum(d["result"] == res for t, d in chain)
    for res in ("round", "trail", "hold", "gave_up"):
        row[f"way.round {res}"] = sum(k == "way.round" and d.get("result") == res for t, g, k, x, y, d in W)
    row["move_refused rows"] = sum(k == "pull.move_refused" for t, g, k, x, y, d in W)
    row["patrol_stand no_spot"] = sum(k == "pull.patrol_stand" and d.get("result") == "no_spot" for t, g, k, x, y, d in W)
    row["deaths"] = sum(k == "death.died" for t, g, k, x, y, d in W)
    out[s] = row

keys = list(next(iter(out.values())))
print("| | " + " | ".join(out) + " | median |\n|---" * 1 + "|---" * (len(out) + 1) + "|")
for k in keys:
    vals = [out[s][k] for s in out]
    med = f"{S.median(vals):g}" if all(isinstance(v, (int, float)) for v in vals) else ""
    print(f"| {k} | " + " | ".join(str(v) for v in vals) + f" | {med} |")
print("\nwoken outside the plan: by whom and how")
for (who, how), n in C.Counter((w[4], w[5].split()[0] if w[5].startswith("spell") else w[5]) for w in wakes).most_common():
    print(f"  {who} {how}: {n}")
print("  spells:", dict(C.Counter(w[5] for w in wakes if w[5].startswith("spell"))))
print("  creatures:", ", ".join(f"{n} {name} {sp}" for (name, sp), n in C.Counter((w[2], w[3]) for w in wakes).most_common(12)))
for w in wakes:
    print("   ", w[0], f"{w[1]:.0f}s", w[2], w[3], w[4], w[5])
def spread(v):
    q = sorted(v)
    return f"n={len(q)} median {S.median(q):.1f} quartiles {q[len(q) // 4]:.1f}-{q[3 * len(q) // 4]:.1f} max {q[-1]:.1f}" if q else "n=0"
print("\nnoticing distance, yd (first creature of a formation, nobody damaged it first)")
print("  standing:", spread([n[1] for n in noticed if not n[6]]))
print("  standing, outside the plan:", spread([n[1] for n in noticed if not n[6] and not n[5]]))
print("  walking:", spread([n[1] for n in noticed if n[6]]))
print("  by 4 yd band:", dict(sorted(C.Counter(int(n[1] // 4 * 4) for n in noticed if not n[6]).items())))
for n in noticed: print("   ", n[0], round(n[1],1), n[2], n[3], n[4], "in pack" if n[5] else "outside", "walks" if n[6] else "")
