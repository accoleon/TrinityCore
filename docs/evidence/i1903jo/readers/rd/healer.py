"""healer.py REF WAVE: the healer per 5 s: effective healing on the tank / on itself / on the others (M), overheal share, casts with their target; the healer's casts in the
tank's last 8 s with the tank's health."""
from common import *
from names import N as DB2
from lib import ref
R = pickle.load(open(sys.argv[1], "rb")); O = pickle.load(open(sys.argv[2], "rb")); AB = R["abil"]
nm = lambda s: AB.get(s) or DB2(s)
SH = {"Healing Wave": "HW", "Chain Heal": "CH", "Riptide": "RT", "Unleash Life": "UL", "Healing Stream Totem": "HST", "Stormstream Totem": "SST", "Surging Totem": "Surg", "Healing Tide Totem": "HTT", "Spirit Link Totem": "SLT", "Purify Spirit": "Pur", "Wind Shear": "WS", "Lightning Bolt": "LB", "Chain Lightning": "CL", "Flame Shock": "FS", "Lava Burst": "LvB", "Nature's Swiftness": "NS", "Astral Shift": "AS", "Spiritwalker's Grace": "SG", "Totemic Projection": "TPj", "Blood Fury": "BF", "Capacitor Totem": "Cap", "Totemic Recall": "TR", "Acid Rain":"", "Healing Surge":"HS"}
r = ref("26582959"); ACT, _ = r.master(); pl = r.players(); T0 = 31.0
who = {a: ("tank" if v["role"] == "tank" else "healer" if v["role"] == "healer" else v["spec"].split("-")[1]) for a, v in pl.items()}
hid = [a for a, m in who.items() if m == "healer"][0]
rc = [(r.fs(e["timestamp"]) - T0, e["abilityGameID"], who.get(e.get("targetID"), "npc" if e.get("targetID", -1) > 0 else "-")) for e in r.events("Casts", "Friendlies", check=False) if e.get("type") == "cast" and e.get("sourceID") == hid]
NAME = {"Viad": "tank", "Kuko": "healer", "Tufl": "Feral", "Tret": "Arms", "Saed": "Outlaw"}
SKIP = {"Gift of the Ox", "Healing Rain", "Lively Totems"}
def casts(n, P):
    if n == "ref": return [(t, nm(s), m) for t, s, m in rc]
    return [(x[0], nm(x[2]), NAME.get((x[4] or "")[:4], "npc" if x[3] else "-")) for x in P["casts"] if x[1] == "healer"]
for n, P in [("ref", R)] + list(O.items()):
    die = next((t for t, m, _ in P.get("deaths", []) if m == "tank"), 60); hdie = next((t for t, m, _ in P.get("deaths", []) if m == "healer"), 999)
    print(f"\n== {n} tank dies {die:.1f} healer dies {hdie:.1f}\n  sec  tank self others over | casts"); CS = casts(n, P)
    for t in range(-10, int(min(60, die + 5)), 5):
        h = [x for x in P["heal"] if t <= x[0] < t + 5 and x[2] == "healer"]
        s = lambda f: sum(x[3] for x in h if f(x[1])) / 1e6; tot = sum(x[3] + x[4] for x in h) or 1
        print(f"{t:5} {s(lambda m: m=='tank'):5.2f}{s(lambda m: m=='healer'):5.2f}{s(lambda m: m not in('tank','healer')):6.2f} {100*sum(x[4] for x in h)/tot:4.0f}% | " + " ".join(f"{SH.get(a,a)}>{m[:3]}" if m != "-" else SH.get(a, a) for q, a, m in CS if t <= q < t + 5 and a not in SKIP and SH.get(a, a)))
