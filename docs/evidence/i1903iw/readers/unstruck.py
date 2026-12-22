"""unstruck.py REF WAVE: every creature that struck a member other than the tank before +4 s: its first row, first tank strike, first strikes of the members, swings on whom."""
from common import *
from names import N as DB2
R = pickle.load(open(sys.argv[1], "rb")); O = pickle.load(open(sys.argv[2], "rb")); AB = R["abil"]
nm = lambda s: "melee" if s in (0, 1) else AB.get(s) or DB2(s)
E = {SPIRIT: "Spi", EFFIGY: "Eff", STRIKER: "Str", GATHERER: "Gat", TENDER: "Ten", MATRIARCH: "Mat", YEARLING: "Yea"}
for n, P in [("ref", R)] + list(O.items()):
    print(f"\n== {n}")
    hit = C.defaultdict(list); dn = C.defaultdict(list)
    for x in P["taken"]:
        if x[6] in E and x[2] in (0, 1): hit[x[7]].append((x[0], x[1], x[3] + x[4], x[6], x[2]))
    for x in P["done"]: dn[x[5]].append((x[0], x[1], x[2], x[3]))
    seen = {k: min([h[0] for h in hit.get(k, [])] + [d[0] for d in dn.get(k, [])]) for k in set(hit) | set(dn)}
    ent = {x[5]: x[4] for x in P["done"]}; ent.update({x[7]: x[6] for x in P["taken"]})
    cr = sorted([k for k in seen if ent.get(k) in E and seen[k] < 6], key=seen.get)
    print("drawn", len(cr), "with a tank strike before +0:", sum(any(d[1] == "tank" and d[0] < 0 for d in dn[k]) for k in cr), " tank casts:", " ".join(f"{x[0]:.1f}:{nm(x[2])}>{E.get(x[3],x[3])}" for x in P["casts"] if x[1] == "tank" and -30 < x[0] < 2 and x[2] not in (124503,)))
    for k in cr:
        early = [h for h in hit[k] if h[1] != "tank" and h[0] < 4]
        if not early and n != "ref": continue
        ft = next((d for d in sorted(dn[k]) if d[1] == "tank"), None); fm = next((d for d in sorted(dn[k]) if d[1] != "tank"), None)
        print(f"  {E[ent[k]]} {str(k)[-6:]} seen {seen[k]:6.1f} tank first {f'{ft[0]:.1f} {nm(ft[2])}' if ft else '-':26} member first {f'{fm[0]:.1f} {fm[1]} {nm(fm[2])}' if fm else '-':36} early swings " + " ".join(f"{h[0]:.1f}:{h[1]}:{h[2]/1e3:.0f}" for h in early[:7]))
