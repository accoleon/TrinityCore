"""legs.py: route legs between pack centres on the navmesh raster: yards direct, and with every left-out creature kept R yd off (its patrol path included)."""
import lane as L, math, csv, sys, re
L.X0, L.X1, L.Y0, L.Y1 = 4090, 4640, -5720, -4940; L.ZMAX = 0
src = open("/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide").read()
SP = {}
for r in csv.DictReader(open("spawns.tsv"), delimiter="\t"): SP[int(r["guid"])] = r
PATH = {r["PathId"]: [tuple(map(float, n.split())) for n in r["w"].split(" | ")] for r in csv.DictReader(open("paths.tsv"), delimiter="\t")}
P = {}
for m in re.finditer(r"^route keystone/blood (\d+) spawn ([\d,]+)", src, re.M): P[m[1]] = [int(x) for x in m[2].split(",")]
P["k1"] = [11000510, 11000513]; P["k4"] = [11000527,11000506,11000522]; P["k6"] = [11000508]; P["k7"] = [11000504]; P["k8"] = [11000528]; P["k9"] = [11000545]
P["k20"] = [12195065]; P["k16"] = [12195009,12195013,12195012,12195010,12195008,12195011]
def spots(s):
    r = SP[s]; out = [(float(r["x"]), float(r["y"]))]
    if r["m"] == "2": out += [(a, b) for a, b, c in PATH[r["p"]]]
    return out
def centre(p):
    v = [SP[s] for s in P[p]]; n = len(v); return tuple(sum(float(r[k]) for r in v) / n for k in "xyz")
if __name__ == "__main__":
    L.G = L.raster_all() if hasattr(L, "raster_all") else L.raster()
    def leg(a, b, out, name):
        A = centre(a) if isinstance(a, str) else a; B = centre(b) if isinstance(b, str) else b
        av = [s for p in out for x in P[p] for s in spots(x)]
        w0 = L.search(A, B, [(0, 0)], 0, 2.5); best = 0; ws = {}
        for r in (8, 10, 12, 14, 16, 17, 18, 20, 24):
            w = L.search(A, B, av, r, 2.5)
            if not w: break
            best = r; ws[r] = round(w[0])
        print(name, "| direct", w0 and round(w0[0]), "| clear of", ",".join(out), "up to", best, "yd |", ws)
    if len(sys.argv) > 1: exec(open(sys.argv[1]).read())
