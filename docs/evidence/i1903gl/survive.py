"""survive.py: the heavy windows of one non-tank (three seconds holding 1200k and more of the five spells at their +24 size; one window per member and 6 s) in the logs and ours: what became of the damage.
raw = before every reduction, as a share of the member's maximum health at its own key; reduced = Versatility, armour, avoidance, defensives; shields; lost; start and lowest health; members within 8 yd;
defensives pressed by the member in the 8 s before, and the time since the last throw. Only hits with an amount or a shield are counted."""
from common import *
LEVEL = {18: 183.4 / 325, 19: 193 / 325, 20: 222 / 325, 21: 244 / 325, 22: 268 / 325, 23: 296 / 325, 24: 1.0, 25: 357 / 325}
U = {RS: 325, BLEED: 284, FEAST: 325, BOLT: 992, GROUND: 650}
DEF = {"Barkskin", "Survival Instincts", "Bear Form", "Frenzied Regeneration", "Die by the Sword", "Defensive Stance", "Impending Victory", "Spell Reflection", "Ignore Pain", "Evasion", "Cloak of Shadows", "Feint", "Crimson Vial",
 "Astral Shift", "Stone Bulwark Totem", "Earth Elemental", "Divine Shield", "Divine Protection", "Blessing of Protection", "Blessing of Sacrifice", "Aura Mastery", "Spirit Link Totem", "Healing Tide Totem", "Rallying Cry", "Blur", "Darkness", "Netherwalk", "Icebound Fortitude",
 "Anti-Magic Shell", "Anti-Magic Zone", "Death Pact", "Death Strike", "Shield of Vengeance", "Regrowth", "Healing Surge", "Word of Glory", "Lay on Hands", "Concentrated Silvermoon Health Potion", "Healthstone", "Vanish", "Bitter Immunity", "Renewal", "Heart of the Wild", "Nature's Vigil", "Burrow", "Gift of the Naaru"}
def windows(r, need=1200):
    H = collections.defaultdict(list); f = LEVEL[r.key]
    for h in r.hits:
        if h[1] != r.tank and h[9] and (h[6] or h[7]): H[h[1]].append(h)
    for g, v in H.items():
        i, last = 0, -9
        s = [h for h in v if h[2] in U]
        for i, h in enumerate(s):
            if h[0] < last + 6: continue
            w = [x for x in s[i:] if x[0] < h[0] + 3]
            if sum(U[x[2]] for x in w) < need: continue
            last = h[0]; a = [x for x in v if h[0] <= x[0] < h[0] + 3]
            raw = sum(U[x[2]] * f * 1e3 for x in w); got = sum(x[6] + x[7] for x in w); yield g, h[0], w, a, raw / h[9], got / h[9], sum(x[7] for x in w) / h[9], sum(x[6] for x in a) / h[9], min(1, (h[8] + h[6]) / h[9]), min(x[8] for x in a) / h[9]
def near(r, g, t):
    def p(m):
        v = r.feet[m]; i = bisect.bisect(v, (t,)); c = [x for x in v[max(0, i - 1):i + 1] if abs(x[0] - t) < 2]; return min(c, key=lambda x: abs(x[0] - t))[1:] if c else None
    a = p(g); o = [p(m) for m in r.role if m != g]; return sum(1 for b in o if a and b and (a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2 < 64)
def pressed(r, g, t):
    if r.kind == "ref": return {n for x, m, sp, n, *_ in r.d["pcasts"] if m == g and t - 8 < x < t + 3 and n in DEF}
    import json
    return {OWNN.get(e[5]["spell"], "") for e in r.d["ev"] if e[2] in ("rotation/cast_verified", "rotation/cast_unverified") and e[1] == g and t - 8 < e[0] < t + 3 and e[5]["spell"] in OWNN}
OWNN = {108271: "Astral Shift", 22812: "Barkskin", 61336: "Survival Instincts", 5487: "Bear Form", 22842: "Frenzied Regeneration", 118038: "Die by the Sword", 386208: "Defensive Stance", 202168: "Impending Victory", 23920: "Spell Reflection", 5277: "Evasion", 31224: "Cloak of Shadows", 1966: "Feint", 185311: "Crimson Vial", 98008: "Spirit Link Totem", 108280: "Healing Tide Totem", 97462: "Rallying Cry"}
if __name__ == "__main__":
    for lab, rs in {"logs +18..+25": [ref(s) for s in REFS], "logs +24": [ref("26582959")], "ours +24": [ours(n) for n in P24], "ours +20": [ours(n) for n in P20]}.items():
        W = [(r, *w) for r in rs for w in windows(r)]; m = lambda i: q([w[i] for w in W], (.25, .5, .75)); fight = sum(sum(1 for t in range(0, int(r.hoard)) if len(alive(r, t)) >= 4) for r in rs) / 60
        print(f"{lab:14s} windows {len(W):3d} = {len(W) / fight:.1f} a minute with 4+ creatures | raw/max {m(5)} | reduced to {q([w[6] / w[5] for w in W], (.25, .5, .75))} of raw | shields {m(7)} | lost, all causes {m(8)} | health at start {m(9)} | lowest {m(10)} | under 20%: {sum(w[10] < .2 for w in W)} | near {q([near(w[0], w[1], w[2]) for w in W], (.25, .5, .75))}")
        p = [pressed(w[0], w[1], w[2]) for w in W]; print("     a defensive pressed 8 s before to 3 s after:", f"{100 * sum(bool(x) for x in p) / len(p):.0f}%", collections.Counter(n for x in p for n in x).most_common(12))
        c = collections.Counter(); [c.update(NAME[x[2]] for x in w[3]) for w in W]; print("     hits:", {k: round(v / len(W), 2) for k, v in c.items()})
