"""Every Fury of the War God of a wave's Nalorakk pulls: who each Echo stops on, by the plan or not, hits a member within 8 s, screams, deaths to Echoing Fury and the
defensives running at a member's second hit. usage: fury.py DB RUN SERVERLOG KEY [LETTER] [-v]   (KEY 24, 20 or new: the wave's suffixes a..h, i..l and m.. ; LETTER: only the wave with this first letter)"""
import sys, os, re, json, collections as C, statistics as S
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903kq/readers"))
from ours import load
ROLE = {268: "tank", 250: "tank", 264: "healer", 65: "healer"}; SPEC = {250: "Blood", 65: "Holy", 71: "Arms", 262: "Elemental", 261: "Subtlety", 268: "Brew", 264: "Resto", 103: "Feral", 260: "Outlaw"}
# own defensives by aura: how long each lasts, s
DEF = {"Icebound Fortitude": 8, "Vampiric Blood": 14, "Anti-Magic Shell": 7, "Dancing Rune Weapon": 14, "Lichborne": 10, "Divine Protection": 8, "Divine Shield": 8, "Astral Shift": 12, "Cloak of Shadows": 5, "Evasion": 10, "Feint": 6,
       "Die by the Sword": 8, "Defensive Stance": 10, "Ignore Pain": 12, "Spell Reflection": 5, "Barkskin": 8, "Survival Instincts": 6, "Fortifying Brew": 15, "Celestial Infusion": 8, "Blessing of Sacrifice": 12, "Anti-Magic Zone": 8, "Stone Bulwark Totem": 10}
IDS = {115203: "Fortifying Brew", 1241059: "Celestial Infusion", 108271: "Astral Shift", 498: "Divine Protection", 642: "Divine Shield", 118038: "Die by the Sword", 5277: "Evasion", 1966: "Feint", 31224: "Cloak of Shadows", 22812: "Barkskin",
       61336: "Survival Instincts", 48792: "Icebound Fortitude", 55233: "Vampiric Blood", 48707: "Anti-Magic Shell", 49028: "Dancing Rune Weapon", 386208: "Defensive Stance", 190456: "Ignore Pain", 23920: "Spell Reflection", 49039: "Lichborne"}   # cast_verified carries the id only
def nm(e): return e.get("spell_name") or IDS.get(e.get("spell"))
def furies(p):
    H = [(t, g, x, y, d) for t, g, k, ty, x, y, d in p["ev"] if k == "Combat.damage" and ty == "taken" and d.get("spell") == 1243408 and d.get("source_entry") == 247301]
    out = []
    for h in H:
        if out and h[0] - out[-1][-1][0] < 12: out[-1].append(h)
        else: out.append([h])
    return out
def screams(log, instances):
    """The script's own lines: a scream is an Echo that reached her or a Forceful Slam nobody soaked."""
    n = C.Counter()
    for l in open(log, errors="replace"):
        m = re.search(r"\] i(\d+) (Echo of Nalorakk .* reached Zul'jarra|Forceful Slam unsoaked)", l)
        if m and int(m[1]) in instances: n["Echo" if m[2].startswith("Echo") else "Slam"] += 1
    return n


def main():
    a = [x for x in sys.argv[1:] if x != "-v"]; v = "-v" in sys.argv; key = a[3]; first = a[4] if len(a) > 4 else ""; want = {"24": "abcdefgh", "20": "ijkl", "new": "mnop"}[key]
    full = C.Counter(); tot = C.Counter(); un = C.Counter(); R = []; pairs = []; dead = C.Counter(); shares = []; second = C.Counter(); lastdeath = []; hitpct = C.defaultdict(list)
    P = [p for p in load(a[0], int(a[1]), "Nalorakk", ("Combat.damage", "Combat.avoid", "Combat.death", "Combat.timeline", "Combat.rotation")) if p["tag"][1] in want and p["tag"].startswith(first)]
    blow = 0
    for p in P:
        p["raw"] = p["deaths"]
        # Shroud of Purgatory's absorbs stand in encounter_death: the deaths are the death events
        p["deaths"] = [(g, t) for t, g, k, ty, x, y, d in p["ev"] if k == "Combat.death" and ty == "died"]
        blow += sum(1 for d in p["raw"] if d[2] == 1243408)
        r = lambda g: ROLE.get(p["who"][g][2], "dealer")
        blocks = [(t, g, d.get("what"), d) for t, g, k, ty, x, y, d in p["ev"] if k == "Combat.avoid" and str(d.get("what", "")).startswith("block")]
        tank = next((g for g in p["who"] if r(g) == "tank"), 0); td = min([t for g, t, *_ in p["deaths"] if g == tank] or [9e9])
        for F in furies(p):
            c = C.Counter(r(h[1]) for h in F); alive = td > F[0][0]
            if alive: tot.update(c); shares.append(c["tank"] / len(F))
            else: tot.update({"after the tank's death": len(F)})
            last = {}
            for t, g, x, y, d in F:
                own = None
                for bt, bg, w, bd in blocks:
                    if bg == g and bt <= t + .05: own = w
                if alive: un[(r(g), "assigned" if own == "block" else "waiting" if own == "block_wait" else "clear" if own == "block_clear" else "neither")] += 1
                hitpct[r(g)].append(100 * d["damage"] / d["max_hp"])
                if g in last and t - last[g] < 8:
                    pairs.append((p["tag"], r(g)))
                    run = [nm(e) for u, gg, k, ty, _, _, e in p["ev"] if gg == g and (ty == "defensive" or ty == "cast_verified" and nm(e) in DEF) and 0 <= t - u <= DEF.get(nm(e), 8)]
                    second[(r(g), bool(run))] += 1
                last[g] = t
            dead_at = {}
            for g, t in p["deaths"]: dead_at[g] = max(t, dead_at.get(g, -99))
            up = [g for g in p["who"] if not any(gg == g and t < F[0][0] for gg, t in p["deaths"]) ]
            if alive and len(up) >= 4: full.update(c)
            if v: print(len(up), "never dead before;", p["tag"], f"{F[0][0]:4.0f} s n{len(F):2} over {F[-1][0]-F[0][0]:4.1f} s", dict(C.Counter(SPEC.get(p['who'][h[1]][2]) for h in F)), "" if alive else "(tank dead)")
        for g, t, *_ in p["deaths"]:
            L = [h for F in furies(p) for h in F if h[1] == g and t - 8 <= h[0] <= t + .1]
            lost = [(d["damage"], d.get("spell")) for tt, gg, k, ty, x, y, d in p["ev"] if gg == g and k == "Combat.damage" and ty == "taken" and t - 8 <= tt <= t + .1]
            by = C.Counter()
            for dm, sp in lost: by[sp] += dm
            if L: lastdeath.append((p["tag"], round(t), SPEC.get(p["who"][g][2]), f"{len(L)} Echoes, {100*by[1243408]/max(sum(by.values()),1):.0f} % of the 8 s", "most" if by.most_common(1)[0][0] == 1243408 else "part"))
    n = sum(tot[k] for k in ("tank", "healer", "dealer")) or 1
    print(f"parties {len(P)}, Furies {len(shares)} with the tank alive; Echoes stopped {n}: " + ", ".join(f"{k} {tot[k]} ({100*tot[k]/n:.0f} %)" for k in ("tank", "healer", "dealer")), "| after the tank's death", tot["after the tank's death"])
    print("tank's share a Fury: median %.0f %%, least %.0f %%" % (100 * S.median(shares), 100 * min(shares)) if shares else "")
    m = sum(full.values()) or 1
    print(f"Furies with four or five members who had not died: Echoes {sum(full.values())}: " + ", ".join(f"{k} {full[k]} ({100*full[k]/m:.0f} %)" for k in ("tank", "healer", "dealer")))
    print("by the plan:", {f"{a} {b}": n for (a, b), n in sorted(un.items())})
    print("a hit, % of maximum health, median:", {k: round(S.median(x)) for k, x in hitpct.items()})
    print("hits within 8 s of the member's last:", dict(C.Counter(r for _, r in pairs)), "; own defensive running at it:", {f"{a} {'yes' if b else 'no'}": n for (a, b), n in sorted(second.items())})
    cry = screams(a[2], {p["inst"] for p in P})
    print("screams from an Echo that got through:", cry["Echo"], "; from a Forceful Slam nobody soaked:", cry["Slam"], "| deaths with Echoing Fury in the last 8 s:", len(lastdeath), "; killing blow Echoing Fury (encounter_death):", blow); [print("  ", *x) for x in lastdeath]
if __name__ == "__main__": main()
