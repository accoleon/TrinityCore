"""Item 1716 arcane2: Arcane bots before (remeasure3, bots bad55cf5f9) and after the Clearcasting stack fix."""
import json, re, sys

def load(path):
    j = json.load(open(path))
    return j[0] if isinstance(j, list) else j

def auras(txt_path, bot):
    """Clearcasting / Overpowered Missiles rows of the bot's own-aura table in a --players text file."""
    out = {}
    lines = open(txt_path).read().splitlines()
    inside = False
    for line in lines:
        if line.startswith(bot + "  ") and "  against " in line:
            inside = True
            continue
        if inside and line and not line.startswith(" ") and re.match(r"^\S+  \S+-\S+  against", line):
            break
        if inside:
            m = re.match(r"^(Clearcasting|Overpowered Missiles)\s+(263725|1277009)\s+([\d.]+)\s+([\d.]*)\s+([\d.]*)\s+([\d.]+)\s+([\d.]*)", line)
            if m:
                out[m.group(1)] = (m.group(3), m.group(4) or "-", m.group(6), m.group(7) or "-")
    return out

def rows(label, path, txt=None):
    j = load(path)
    ref = j["ref"]
    k = ref["kill"]
    print(f"{label}: kill {k['ours_s']:.1f} s, reference {k['ref_s']:.1f} s, band {k['band_lo_s']:.1f}-{k['band_hi_s']:.1f} s: {k['verdict']}")
    for p in ref["pairs"]["pairs"]:
        if p["spec"] != "Mage-Arcane":
            continue
        ab = {a["ability"]: a for a in p["abilities"] if a["kind"] == "damage"}
        mins = ref["players"]["ours_s"] / 60.0
        rmins = ref["players"]["ref_s"] / 60.0
        ratio = p["dps"] / p["ref_dps"]
        flag = "" if 0.80 <= ratio <= 1.25 else " *"
        print(f"  {p['bot']:13s} {p['label']:14s} dps {p['dps']:6.1f} / {p['ref_dps']:6.1f} k/s  ratio {ratio:.2f}{flag}")
        for name in ("Arcane Missiles", "Arcane Barrage", "Prismatic Bolt", "Arcane Blast"):
            a = ab.get(name)
            if not a:
                continue
            pc = a["per_cast"] or 0
            rpc = a["ref_per_cast"] or 0
            print(f"      {name:16s} casts {a['casts']:3d} / {a['ref_casts']:3d}  per min {a['casts']/mins:5.1f} / {a['ref_casts']/rmins:5.1f}"
                  f"  per cast {pc/1000:6.1f} / {rpc/1000:6.1f} k")
        if txt:
            for name, (pm, rpm, up, rup) in auras(txt, p["bot"]).items():
                print(f"      {name:16s} gains/min {pm} / {rpm}  uptime {up} / {rup} %")

print(__doc__)
print("ours / reference player; * = outside 0.80-1.25\n")
for label, path, txt in [a.split("=") + [None] if len(a.split("=")) == 2 else a.split("=") for a in sys.argv[1:]]:
    rows(label, path, txt)
    print()
