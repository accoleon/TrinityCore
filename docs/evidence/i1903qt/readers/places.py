"""places.py LITE.pkl PICKLES FORCES.pkl: seconds, creatures alive, seconds out of combat and enemy forces at each place of the key, the four +20 keys beside the +21 log
(22980036) and the +24 log (26968381). LITE.pkl: lite.py. A place runs from its first blow to the first blow of the next one; `in 8+` = its seconds with eight or more alive."""
import sys, pickle, collections as C
sys.path.insert(0, "/tmp/qt/docs/evidence/i1903qf/readers"); import mj, keys
L = pickle.load(open(sys.argv[1], "rb")); F = pickle.load(open(sys.argv[3], "rb")); K = {P["s"]: keys.build(P) for P in mj.load(sys.argv[2]) if P["lv"] == 20}
NAMES = ["start", "first gather", "second gather", "third gather", "The Hoardmonger", "walk to the valley", "valley", "snow field", "ridge", "Sentinel of Winter", "walk to the stairs", "stairs and causeway", "Loa Speaker Nanea", "Nalorakk"]
def first(s, ents, after): return min(a for g, (a, b) in s["life"].items() if s["ent"][g] in ents and a > after)
R = {}
for k, name, second, third, valley, snow, ridge in (("22980036", "log +21", 114, 200, 467, 569, 735), ("26968381", "log +24", 118, 196, 506, 637, 827)):
    s = L[k]; b = s["boss"]; R[name] = (s, [0, first(s, {241813, 241816, 241809}, 0), second, third, b[0][0], b[0][1], valley, snow, ridge, b[1][0], b[1][1], first(s, {245143, 245146, 245190}, b[1][1]), first(s, {244889}, b[1][1]), b[2][0], b[2][1]])
for p, o in K.items():
    s = L["qf" + p]; b = s["boss"]; q = lambda *r: min(x[0] for n in r for x in o["pulls"][n]); R[p + " +20"] = (s, [0, q(1, 2, 3), q(6, 7), q(8), b[0][0], b[0][1], q(10, 11, 12), q(16, 17), q(25, 26, 27), b[1][0], b[1][1], q(30, 31), first(s, {244889}, b[1][1]), b[2][0], b[2][1]])
print("place | " + " | ".join(R)); T = C.defaultdict(list)
for i, n in enumerate(NAMES):
    c = []
    for k, (s, m) in R.items():
        a, b = m[i], m[i + 1]; r = range(int(a), int(b)); al = [s["alive"].get(j, 0) for j in r]; T[n].append(b - a)
        c.append(f"{b - a:.0f}s ooc {sum(not s['fight'][j] for j in r)} alive {sum(al) / max(1, len(al)):.1f} 8+ {sum(x >= 8 for x in al)} f {sum(F.get(s['ent'][g], 0) for g, t in s['kill'].items() if a <= t < b)}")
    print(n, "|", " | ".join(c))
print("\nseconds a key over the +21 log, mean of the four +20 keys (and over the +24 log)")
for n, v in sorted(T.items(), key=lambda x: x[1][0] - sum(x[1][2:]) / 4): print(f"{n:20} {sum(v[2:]) / 4 - v[0]:+6.0f} ({sum(v[2:]) / 4 - v[1]:+.0f}) | keys {' '.join(f'{x - v[0]:+.0f}' for x in v[2:])}")
