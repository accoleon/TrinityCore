"""Per-spec ratio (ours / the reference player's spec, telemetry `Per spec` table: dps ratio for damage and tank specs,
hps ratio for healers) per kill, the median across specs per kill, and Fire Pyroblast / Elemental Lava Burst per cast.
usage: summarize.py LABEL=FILE ..."""
import re, statistics, sys
HEAL = {"Druid-Restoration", "Priest-Discipline", "Priest-Holy", "Shaman-Restoration", "Paladin-Holy"}
runs = [a.split("=", 1) for a in sys.argv[1:]]
tables, percast, kill = {}, {}, {}
for label, path in runs:
    text = open(path).read()
    m = re.search(r"kill, \S+ \(([\d.]+) s\)", text); kill[label] = m.group(1) if m else "?"
    sec = text.split("Per spec: players and median k/s per player", 1)[1].split("\n\n", 1)[0].splitlines()[2:]
    t = {}
    for line in sec:
        f = line.split()
        spec = f[0]
        nums = [x for x in re.split(r"\s{2,}", line.strip())]
        cols = re.split(r"\s+", line.strip())
        # spec role [(dps)] n ref_n dps ref_dps ratio hps ref_hps ratio ...
        i = 2 if cols[1] != "off-role" else 3
        vals = cols[i:]
        dps_ratio, hps_ratio = vals[4], vals[7] if len(vals) > 7 else ""
        t[spec] = float(hps_ratio if (spec in HEAL and "off-role" not in line) else dps_ratio) if (hps_ratio if spec in HEAL and "off-role" not in line else dps_ratio) not in ("",) else None
    tables[label] = t
    pc = {}
    for who, spell in (("Mage-Fire", "Pyroblast"), ("Shaman-Elemental", "Lava Burst")):
        for blk in re.finditer(r"^(\S+)\s+%s\s+against (%s \d)[^\n]*\n(.*?)\n\n" % (who, who), text, re.S | re.M):
            for line in blk.group(3).splitlines():
                c = line.split()
                if line.startswith(spell + " ") and c[len(spell.split())] == "damage":
                    k = len(spell.split()) + 1
                    pc[blk.group(2)] = (blk.group(1), c[k], c[k + 1], c[k + 2], c[k + 3])
    percast[label] = pc
specs = sorted({s for t in tables.values() for s in t})
print("kill seconds: " + "  ".join("%s %s s" % (l, kill[l]) for l, _ in runs))
print("%-22s" % "spec" + "".join("%10s" % l for l, _ in runs))
for s in specs:
    print("%-22s" % s + "".join("%10s" % (("%.2f" % tables[l][s]) if tables[l].get(s) is not None else "-") for l, _ in runs))
print("%-22s" % "median across specs" + "".join("%10.2f" % statistics.median(v for v in tables[l].values() if v is not None) for l, _ in runs))
print()
print("per cast (ours / reference): casts, ref casts, per cast, ref per cast")
for l, _ in runs:
    for ref, (bot, n, rn, pcv, rpc) in sorted(percast[l].items()):
        print("  %-8s %-22s %-14s casts %3s/%-3s per cast %7s / %7s  ratio %.2f" % (l, ref, bot, n, rn, pcv, rpc, float(pcv) / float(rpc)))
