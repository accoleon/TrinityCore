"""Shared reading of /tmp/gk/<party>.pkl (extract.py): members, deaths, health, hits, casts, defensives."""
import pickle, collections, bisect
PARTIES = ["ta", "tb", "tc", "td", "te", "tf", "ua", "ub", "uc", "ud", "ue", "uf"]
ROLE = {"Viad": "Tank", "Kuko": "Resto", "Tufl": "Feral", "Tret": "Arms", "Saed": "Outlaw"}
SP = {1238439: "Razor Dive", 1238440: "Razor Dive", 1297701: "Rotten Supplies", 1297699: "Rotten Supplies", 1241214: "Earth Bolt", 1238725: "Feast of Misery", 1238687: "Feast of Misery", 0: "melee", 124255: "Stagger"}
POT = "Concentrated Silvermoon Health Potion"
# spell: (name, shortest seconds between two casts seen in the wave, seconds it stands)
OWN = {"Resto": {108271: ("Astral Shift", 89, 12)},
       "Feral": {22812: ("Barkskin", 60, 12), 61336: ("Survival Instincts", 180, 6), 5487: ("Bear Form", 0, 4), 22842: ("Frenzied Regeneration", 36, 3)},
       "Arms": {118038: ("Die by the Sword", 107, 8), 386208: ("Defensive Stance", 6, 999), 202168: ("Impending Victory", 25, 0), 23920: ("Spell Reflection", 20, 5)},
       "Outlaw": {5277: ("Evasion", 120, 10), 31224: ("Cloak of Shadows", 120, 5), 1966: ("Feint", 15, 6), 185311: ("Crimson Vial", 30, 4)},
       "Tank": {115203: ("Fortifying Brew", 360, 15), 322109: ("Touch of Death", 90, 0), 1241059: ("Celestial Infusion", 45, 8)}}
GROUP = {98008: ("Spirit Link Totem", 180, "Resto"), 108280: ("Healing Tide Totem", 119, "Resto"), 97462: ("Rallying Cry", 180, "Arms"), 378081: ("Nature's Swiftness", 59, "Resto")}
class Party:
    def __init__(s, n):
        d = pickle.load(open(f"/tmp/gk/{n}.pkl", "rb")); s.n, s.hoard, s.ev, s.t0 = n, d["hoard"], d["ev"], d["t0"]; s.role = {g: ROLE[x] for g, x in d["names"].items()}; s.gid = {r: g for g, r in s.role.items()}; s.pg = {f"Player-1-{g:08X}": g for g in s.role}
        s.taken = collections.defaultdict(list); s.heals = collections.defaultdict(list); s.casts = collections.defaultdict(list); s.hp = collections.defaultdict(list); s.deaths = []; s.revived = []; s.pots = collections.defaultdict(list); s.auras = collections.defaultdict(list); s.seen = {}; s.mob = {}
        for t, g, k, x, y, p in s.ev:
            if k == "damage/taken": s.taken[g].append((t, p, x, y)); s.hp[g].append((t, p["hp"] / max(p["max_hp"], 1), p["hp"], p["max_hp"]))
            elif k == "heal/done" and p.get("target_guid") in s.pg:
                q = s.pg[p["target_guid"]]; s.heals[q].append((t, g, p)); s.hp[q].append((t, p["target_hp"] / max(p["target_max_hp"], 1), p["target_hp"], p["target_max_hp"]))
            elif k in ("rotation/cast_verified", "rotation/cast_unverified"): s.casts[g].append((t - p.get("read_ms", 0) / 1000, p["spell"], p.get("target")))
            elif k == "death/died" and t > 0: s.deaths.append((t, g, p, x, y))
            elif k == "death/revived": s.revived.append((t, g))
            elif k == "consumable/used": s.pots[g].append((t, p["name"]))
            elif k == "metrics/aura": s.auras[g].append((t, p["what"], p["spell"], p.get("caster"), p.get("remaining_ms"), p.get("max_duration_ms")))
            if k == "damage/done" and p["target_guid"].startswith(("Creature", "Vehicle")) or k == "damage/taken" and p["source_guid"].startswith(("Creature", "Vehicle")):
                m = p["target_guid"] if k == "damage/done" else p["source_guid"]; e = p["target_entry"] if k == "damage/done" else p["source_entry"]; q = s.mob.setdefault(m, [t, t, 0, e, p.get("target") or p.get("source"), None]); q[1] = t
                if k == "damage/done":
                    q[2] += p["amount"] or 0
                    if p["killed"]: q[5] = t
        for g in s.hp: s.hp[g].sort(key=lambda a: a[0])
    def health(s, g, t):
        i = bisect.bisect_right(s.hp[g], t, key=lambda a: a[0]) - 1; return s.hp[g][i][1] if i >= 0 else 1.0
    def alive(s, g, t):
        a = [(x, 0) for x, q, *_ in s.deaths if q == g and x < t] + [(x, 1) for x, q in s.revived if q == g and x < t]; return not a or max(a)[1] == 1
    def mobs(s, t, slack=3): return [(m, q) for m, q in s.mob.items() if q[0] <= t + .1 and q[1] >= t - slack and (q[5] is None or q[5] > t) and q[3] not in (245567,)]
    def used(s, g, sp, t, cd=None):
        v = [x for x, q, _ in s.casts[g] if q == sp and x <= t]; return max(v) if v else None
    def firsts(s):
        "deaths with the four others alive"
        return [d for d in s.deaths if d[0] < s.hoard and all(s.alive(g, d[0]) for g in s.role if g != d[1])]
