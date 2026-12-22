"""where.py DB RUN PICKLE [FROM TO]: each second of a member from the collapse on: what its single-target strikes hit (S first Spirit, s another, E Effigy, T Tender, G/K/M/Y the rest),
or why it struck nothing (x dead, h held by the threat ceiling, . nothing), and below it the target order it held (f focus Spirit, e focus Effigy, o other focus, c escort, g guard). Totals per party."""
import sys, pickle, sqlite3, json
from common import *
from names import N as DB2
R = pickle.load(open("ref.pkl", "rb")); O = pickle.load(open(sys.argv[3], "rb")); run = int(sys.argv[2])
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); LO, HI = (int(sys.argv[4]), int(sys.argv[5])) if len(sys.argv) > 5 else (-5, 35)
AB = R["abil"]; nm = lambda s: "melee" if s in (0, 1) else AB.get(s) or DB2(s)
ST = {"Feral": {"melee", "Ferocious Bite", "Rake", "Ravage", "Shred"}, "Arms": {"melee", "Mortal Strike", "Execute", "Overpower", "Heroic Strike", "Slam"},
      "Outlaw": {"melee", "Between the Eyes", "Dispatch", "Sinister Strike", "Dispatch (Coup de Grace)", "Pistol Shot"}, "tank": {"melee", "Tiger Palm", "Blackout Kick"}}
L = {SPIRIT: "s", EFFIGY: "E", STRIKER: "K", GATHERER: "G", TENDER: "T", MATRIARCH: "M", YEARLING: "Y"}
def line(P, m):
    k1 = next((x[5] for x in sorted(P["done"], key=lambda x: x[0]) if x[4] == SPIRIT and x[0] > -15), None); B = C.defaultdict(C.Counter)
    for x in P["done"]:
        if x[1] == m and LO <= x[0] < HI and nm(x[2]) in ST[m]: B[int(x[0] // 1)]["S" if x[5] == k1 else L.get(x[4], "?")] += x[3]
    return "".join(B[i].most_common(1)[0][0] if B[i] else "." for i in range(LO, HI))
def ours(P, m):
    s = list(line(P, m)); T = P["T"]; o = [" "] * (HI - LO); held = dead = False; at = None; ev = []
    for t, f, y, p in c.execute("select t,feature,type,payload from event where run_id=? and guid=? and type in ('threat_hold','died','revived','order') order by t,id", (run, P["guid"][m])): ev.append(((t - T) / 1000, y, json.loads(p)))
    j = 0; cur = " "; oid = None
    for i in range(LO, HI):
        while j < len(ev) and ev[j][0] < i + 1:
            t, y, d = ev[j]; j += 1
            if y == "threat_hold": held = d["what"].startswith("hold")
            elif y == "died": dead = True
            elif y == "revived": dead = False
            elif d.get("kind") == "target":
                if d["state"] == "accepted": oid = d["order_id"]; cur = {"escort": "c", "guard": "g", "focus": {SPIRIT: "f", EFFIGY: "e"}.get(d["target_entry"], "o")}.get(d["role"], "?")
                elif d["state"] in ("landed", "missed", "cancelled", "refused") and d["order_id"] == oid: cur = " "
        o[i - LO] = cur
        if s[i - LO] == ".": s[i - LO] = "x" if dead else "h" if held else "."
        elif s[i - LO] != ".": pass
    return "".join(s), "".join(o)
print(" " * 11 + "".join("|" if i % 5 == 0 else " " for i in range(LO, HI)), "from", LO)
for m in ("tank", "Feral", "Arms", "Outlaw"):
    print(f"{m:7}ref {line(R, m)}")
    for k, P in O.items():
        a, b = ours(P, m); z = a[-LO:-LO + 31]
        print(f"{m:7}{k:4}{a}   0..31: Spirit {sum(ch in 'Ss' for ch in z)} other {sum(ch in 'EKGTMY?' for ch in z)} held {z.count('h')} dead {z.count('x')} nothing {z.count('.')}")
        if m != "tank": print(" " * 11 + b)
