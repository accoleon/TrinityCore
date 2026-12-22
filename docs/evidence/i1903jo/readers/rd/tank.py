"""tank.py REF.pkl WAVE.pkl [STEP]: the tank from -10 to +60 in STEP s: lowest health, swings (hit/avoided), damage before Stagger, into Stagger, Stagger ticks,
purified, other health removed, healing by healer / self, yards walked, creatures within the swings, casts of its survival kit. Reference beside every party."""
from common import *
from names import N as DB2
import math
R = pickle.load(open(sys.argv[1], "rb")); O = pickle.load(open(sys.argv[2], "rb")); ST = float(sys.argv[3]) if len(sys.argv) > 3 else 5
AB = R["abil"]; nm = lambda s: "melee" if s in (0, 1) else DB2(s) if not AB.get(s) else AB[s]
KIT = {119582: "PB", 1241059: "CI", 115203: "FB", 120954: "FB", 115399: "BoB", 322101: "EH", 132578: "Niu", 119381: "Sweep", 116844: "RoP", 122278: "DH", 109132: "Roll", 116841: "Lust", 115546: "Provoke",
       121253: "KS", 115181: "BoF", 205523: "BoK", 100780: "TP", 325153: "EK", 322729: "SCK", 123986: "Chi", 1236616: "Pot", 1262857: "HPot", 115078: "Para", 322109: "ToD"}
def hp(P, name):
    if name != "ref": return [(x[0], 100 * x[11] / x[8]) for x in P["taken"] if x[1] == "tank" and x[11] is not None and x[8]]
    return P["thp"]
for nme, P in [("ref", R)] + list(O.items()):
    print(f"\n== {nme}  tank dies {[round(t,1) for t,m,_ in P.get('deaths',[]) if m=='tank'][:1]}  deaths {[(round(t,1),m) for t,m,_ in P.get('deaths',[])][:5]}")
    print("  sec  hpmin swing avoid  raw  stIn tick purge other | heal self | casts")
    H = hp(P, nme); t = -10.0
    while t < 60:
        w = lambda x: t <= x[0] < t + ST
        T = [x for x in P["taken"] if w(x) and x[1] == "tank"]; TK = [x for x in T if x[2] == 124255]; N_ = [x for x in T if x[2] != 124255]
        sw = [x for x in N_ if x[2] in (0, 1)]; av = [x for x in sw if x[10] in ("dodge", "parry", "miss")]
        raw = sum(x[3] + x[4] for x in N_)
        stin = sum(x[12] for x in N_) if nme != "ref" else sum(x[3] for x in P["stag"] if w(x))
        pur = sum(x[2] for x in P.get("cleared", []) if w(x)); h = [x for x in P["heal"] if w(x) and x[1] == "tank"]
        c = C.Counter(KIT[x[2]] for x in P["casts"] if w(x) and x[1] == "tank" and x[2] in KIT)
        hh = [v for s, v in H if t <= s < t + ST]
        print(f"{t:5.0f} {min(hh) if hh else -1:6.0f} {len(sw):5} {len(av):5} {raw/1e6:5.1f} {stin/1e6:5.1f} {sum(x[3]+x[4] for x in TK)/1e6:5.1f} {pur/1e6:5.1f} {sum(x[3] for x in N_)/1e6:5.1f} | {sum(x[3] for x in h if x[2]=='healer')/1e6:4.1f} {sum(x[3] for x in h if x[2]=='tank')/1e6:4.1f} | " + " ".join(f"{k}{v if v>1 else ''}" for k, v in c.items()))
        t += ST
