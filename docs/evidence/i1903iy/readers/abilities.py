"""Each ability of the Sentinel of Winter per 63.1 s of fight: ours (kills and wipes apart) beside the stored references.
usage: abilities.py REF_POS_DIR DB RUN [DB RUN ...]"""
import sys, glob, os, collections as C, statistics as S
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903dv"))
from ref_geometry import Run
from ours import load, role
AB = [(1235549, "Glacial Torment tick"), (1235635, "Raging Squall impact"), (1235641, "Raging Squall touch"), (1235795, "Frostspike impact"), (1235829, "Winter's Shroud"),
      (1263590, "Rimeshatter"), (1263597, "Rime Detonation"), (1235658, "Frozen Tempest"), (1297749, "outside the eye"), (1236289, "Blizzard's Wrath"), (0, "boss melee")]
rows = []
for f in sorted(glob.glob(sys.argv[1] + "/pos_*.json")):
    r = Run(f); n = C.Counter(); a = C.Counter(); u = C.defaultdict(list)
    for e in r.ev:
        if e["dt"] != "DamageTakenF" or e["type"] != "damage" or not 0 <= r.t(e) <= r.len or e.get("targetID") not in r.players: continue
        s = e.get("abilityGameID"); src = r.act.get(e.get("sourceID"), {}).get("name")
        if s == 1: s = 0 if src == "Sentinel of Winter" else None
        if s is None: continue
        n[s] += 1; a[s] += e.get("amount", 0) + e.get("absorbed", 0); u[s].append(e.get("unmitigatedAmount") or 0)
    if r.lvl >= 14: rows.append(("ref+%d" % r.lvl, r.len, n, a, u))
for db, run in zip(sys.argv[2::2], sys.argv[3::2]):
    for p in load(db, int(run), "Sentinel of Winter", ("Combat.damage",)):
        n = C.Counter(); a = C.Counter(); u = C.defaultdict(list)
        for t, g, k, ty, x, y, d in p["ev"]:
            if ty != "taken" or not 0 <= t <= p["len"] + 1: continue
            s = d.get("spell"); 
            if s == 0 and d.get("source") != "Sentinel of Winter": continue
            n[s] += 1; a[s] += (d.get("damage") or 0) + (d.get("absorbed") or 0); u[s].append(d.get("original") or 0)
        rows.append(("%s %s" % (p["tag"], p["result"]), p["len"], n, a, u))
print("hits per 63.1 s of the pull / damage taken with absorbs in millions per 63.1 s / unmitigated hit, median k")
print("%-22s" % "ability" + "".join("%17s" % ("%s %.0fs" % (x[0], x[1])) for x in rows))
for s, name in AB:
    print("%-22s" % name + "".join("%17s" % ("%.1f/%.2f/%.0f" % (x[2][s] * 63.1 / x[1], x[3][s] * 63.1 / x[1] / 1e6, S.median(x[4][s]) / 1e3 if x[4][s] else 0)) for x in rows))
