"""The healer beside the reference: casts per minute, healing by spell, mana, own and group cooldowns of every member with their seconds.
usage: healing.py REF_POS_JSON DB RUN ID,ID..."""
import sys, os, collections as C
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903dv"))
from ref_geometry import Run
from ours import load, role
CLS = {"Monk": "Brew", "Shaman": "Resto", "Druid": "Feral", "Warrior": "Arms", "Rogue": "Outlaw"}
NAMES = {61295: "Riptide", 1064: "Chain Heal", 73685: "Unleash Life", 8004: "Healing Surge", 77472: "Healing Wave", 77130: "Purify Spirit", 5394: "Healing Stream Totem", 157153: "Cloudburst Totem", 73920: "Healing Rain", 444995: "Surging Totem", 98008: "Spirit Link Totem", 108280: "Healing Tide Totem", 108271: "Astral Shift", 114052: "Ascendance", 192058: "Capacitor", 198838: "Earthen Wall", 378597: "Acid Rain", 51505: "Lava Burst", 188196: "Lightning Bolt", 188389: "Flame Shock", 57994: "Wind Shear",
         115203: "Fortifying Brew", 322507: "Celestial Brew", 1241059: "Celestial Infusion", 122278: "Dampen Harm", 61336: "Survival Instincts", 22812: "Barkskin", 118038: "Die by the Sword", 23920: "Spell Reflection", 97462: "Rallying Cry", 185311: "Crimson Vial", 31224: "Cloak of Shadows", 5277: "Evasion", 1966: "Feint", 202168: "Impending Victory", 22842: "Frenzied Regeneration", 5487: "Bear Form", 190456: "Ignore Pain", 119582: "Purifying Brew", 386208: "Defensive Stance", 2825: "Bloodlust", 6262: "Healthstone"}
DEF = (115203, 322507, 1241059, 122278, 61336, 22812, 118038, 23920, 97462, 185311, 31224, 5277, 1966, 202168, 22842, 5487, 98008, 108280, 108271, 114052, 2825, 386208)
def out(name, l, casts, mana):
    print(f"== {name} {l:.0f} s; healer mana {mana}")
    c = C.Counter(s for w, s, t in casts if w == "Resto")
    print("   healer casts a minute: " + ", ".join(f"{NAMES.get(s, s)} {n*60/l:.1f}" for s, n in c.most_common(18)))
    for w in ("Brew", "Resto", "Feral", "Arms", "Outlaw"):
        d = C.defaultdict(list)
        for x, s, t in casts:
            if x == w and s in DEF: d[s].append(round(t))
        print(f"   {w}: " + "; ".join(f"{NAMES[s]} {v if len(v) < 9 else str(len(v)) + ' casts'}" for s, v in sorted(d.items())))
r = Run(sys.argv[1])
casts = [(CLS.get(r.n(e["sourceID"]), "?"), e["abilityGameID"], r.t(e)) for e in r.ev if e["dt"] == "CastsF" and e["type"] == "cast" and e["sourceID"] in r.players and -3 <= r.t(e) <= r.len]
h = next(p for p in r.players if r.n(p) == "Shaman"); mana = {}
for e in r.ev:
    if e.get("sourceID") == h and e.get("resourceActor") == 1:
        for q in e.get("classResources", []):
            if q["type"] == 0 and r.t(e) >= 0: mana[int(r.t(e) // 30 * 30)] = round(100 * q["amount"] / q["max"])
out("reference", r.len, casts, mana)
for p in load(sys.argv[2], int(sys.argv[3]), "Sentinel of Winter", ("Combat.rotation", "Encounter.pull"), [int(x) for x in sys.argv[4].split(",")]):
    casts = [(role(p, g), d.get("spell"), t) for t, g, f, ty, x, y, d in p["ev"] if f == "Combat.rotation" and ty == "cast_verified" and 0 <= t <= p["len"]]
    mana = {}
    for t, g, f, ty, x, y, d in p["ev"]:
        if f == "Encounter.pull" and ty == "power" and role(p, g) == "Resto": mana[round(t)] = d.get("pct") or d.get("mana_pct") or str(d)[:80]
    out(f"{p['tag']} {p['result']}", p["len"], casts, dict(list(mana.items())[:14]))
