"""usage: python3 places.py kills.json: where the logs put the Bonespiked hits round the Bonespike Slam's facing, beside the seconds members stood there, and the touched Rotten Mushrooms round the room's centre."""
import collections, json, math, statistics as st, sys
CX, CY = 5240.93, 4246.46; K_ = json.load(open(sys.argv[1])); hit = collections.Counter(); stood = collections.Counter(); after = collections.Counter(); T = []; R = []
def ticks(K, spell):
    out = collections.defaultdict(list)
    for e in K["taken"]:
        if e["abilityGameID"] == spell and str(e["targetID"]) in K["players"]: out[str(e["targetID"])].append(e)
    return out
rows = lambda K, ids: sorted(q for k, v in K["pos"].items() if k.split(".")[0] in ids for q in v)
turn = lambda a: (a + math.pi) % (2 * math.pi) - math.pi
for K in K_:
    slam = [(e["t"], -e["facing"] / 100) for e in K["ecasts"] if e["abilityGameID"] == 1235129 and e["type"] == "cast" and e.get("facing") is not None]; spikes = ticks(K, 1235405)
    for i in K["players"]:
        for q in spikes[i]:
            pre = [s for s in slam if s[0] <= q["t"]]
            if pre and q.get("x"): dx, dy = q["x"] / 100 - CX, q["y"] / 100 - CY; a = min(abs(turn(math.atan2(dy, dx) - s[1])) for s in pre[-2:]); hit[int(math.degrees(a) // 15) * 15] += 1; R.append(math.hypot(dx, dy)); after[int((q["t"] - pre[-1][0]) // 6) * 6] += 1
        p = rows(K, {i})
        for a, b in zip(p, p[1:]):
            pre = [s for s in slam if s[0] + .3 <= a[0]]
            if pre and a[0] - pre[-1][0] <= 40: stood[int(math.degrees(abs(turn(math.atan2(a[2] - CY, a[1] - CX) - pre[-1][1]))) // 15) * 15] += min(b[0] - a[0], 1)
    boss = rows(K, {i for i, g in K["npc"].items() if g == 241812}); spores = ticks(K, 1234846)
    for a in (e["t"] for e in K["ecasts"] if e["abilityGameID"] == 1234233):
        b = min(boss, key=lambda q: abs(q[0] - a - 1))
        for v in spores.values():
            last = None
            for e in sorted(v, key=lambda e: e["t"]):
                if a <= e["t"] <= a + 20 and (last is None or e["t"] - last > 2.7) and e.get("x"): T.append((e["x"] / 100 - CX, e["y"] / 100 - CY, b[1] - CX, b[2] - CY))
                last = e["t"]
q = lambda v: " ".join(f"{sorted(v)[int(f * (len(v) - 1))]:.1f}" for f in (.1, .25, .5, .75, .9, 1))
print(f"{len(K_)} kills: {', '.join(str(k['run']) + ' +' + str(k['level']) for k in K_)}")
print("Bonespiked hits by degrees off the facing of the last two slams (member-seconds within 40 s of the last slam):", ", ".join(f"{d}-{d + 15}: {hit[d]} ({stood[d]:.0f})" for d in range(0, 180, 15)))
print("  yards from the slam's place, 10/25/50/75/90/100%:", q(R)); print("  seconds after the slam:", ", ".join(f"{k}-{k + 6}: {v}" for k, v in sorted(after.items())))
print(f"{len(T)} touched mushrooms, yards from the room's centre:", q([math.hypot(*t[:2]) for t in T]))
far = [t for t in T if math.hypot(*t[2:]) >= 12]; u = [(t[0] * t[2] + t[1] * t[3]) / math.hypot(*t[2:]) for t in far]
print(f"  with the boss 12 yd or more off the centre ({len(far)}, mean {st.mean(math.hypot(*t[2:]) for t in far):.0f} yd): the touches lie {st.mean(u):.1f} +- {st.pstdev(u) / len(u) ** .5:.1f} yd toward the boss")
