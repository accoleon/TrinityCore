"""abilities.py DB RUN REFDIR: the encounter's damage abilities, ours beside the stored kills, by keystone level: hits a minute on the tank and on each other member, the unmitigated hit at
the median, damage taken a second (absorbed included) on the whole party. Our side: every first pull of a party until its first death or its end; the kills: whole fight, keys 19-21 and 23-25."""
import sys, os, json, glob, collections as C, statistics as S
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ours import load, role
N = {1: "melee", 1242887: "Echoing Maul", 1297793: "Overwhelming Onslaught", 1297797: "Forceful Slam", 1243408: "Echoing Fury", 1255577: "Spectral Slash", 1262253: "scream"}
A = C.defaultdict(lambda: C.defaultdict(list)); M = C.defaultdict(lambda: [0, 0, 0])
def add(side, sec, others, rows):
    m = M[side]; m[0] += sec; m[1] += 1; m[2] += others * sec
    for ab, tank, un, dmg in rows: A[side][ab].append((tank, un, dmg))
seen = set()
for p in load(sys.argv[1], int(sys.argv[2]), "Nalorakk", ("Combat.damage",)):
    if p["tag"] in seen: continue
    seen.add(p["tag"]); end = min([p["len"]] + [d[1] for d in p["deaths"]]); r = []
    for t, g, k, ty, x, y, d in p["ev"]:
        if ty != "taken" or not 0 <= t <= end: continue
        a = d.get("spell") or 1
        if a in N and d.get("source") in ("Nalorakk", "Echo of Nalorakk", "Zul'jarra"): r.append((a, role(p, g) == "Brew", d.get("original") or 0, (d.get("damage") or 0) + (d.get("absorbed") or 0)))
    add("ours +24" if p["tag"][0] in "jk" else "ours +20", end, 4, r)
for f in glob.glob(sys.argv[3] + "/*.json"):
    d = json.load(open(f)); k = d["key"]
    side = "kills +19 to +21" if 19 <= k <= 21 else "kills +23 to +25" if 23 <= k <= 25 else None
    if not side: continue
    tank = {s["actor_id"] for s in d["specs"] if s["role"] == "tank"}
    add(side, (d["win"][1] - d["win"][0]) / 1000, 4, [(e["abilityGameID"], e["targetID"] in tank, e.get("unmitigatedAmount") or 0, e.get("amount", 0) + (e.get("absorbed") or 0)) for e in d["taken"] if e["type"] == "damage" and e["abilityGameID"] in N and e.get("targetID") in d["players"]])
for side, m in sorted(M.items(), key=lambda q: (q[0][-2:], q[0])):
    print(f"== {side}: {m[1]} fights, {m[0]/m[1]:.0f} s each")
    for ab, n in N.items():
        r = A[side][ab]; T = [x for x in r if x[0]]; O = [x for x in r if not x[0]]; big = sorted(x[1] for x in r if x[1])
        print(f"   {n:23} tank {len(T)/m[0]*60:5.2f}/min  other member {len(O)/m[2]*60:5.2f}/min  hit {S.median(big)/1e3 if big else 0:7.0f}k  party {sum(x[2] for x in r)/m[0]/1e3:6.1f}k/s")
