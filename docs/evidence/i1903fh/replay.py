#!/usr/bin/env python3
"""Both fights at +24 from the pull to the kill as five health bars, 0.1 s steps. replay.py [DRAWS]

Damage: the +24 reference's logged hits, as they landed (ref); for our party the boss's hits are drawn from our script's schedule (marks and Torment targets at
random, the hit size of ../i1903ee, the share left per specialization with and without its own defensive of ../i1903ey/projection.txt), and the carried pack's hits are the
logged ones. The tank takes the reference Brewmaster's logged hits and its own logged healing (its survival rules are not in question here) plus what our script adds: swings during Fury and the
storm; the Echoes it blocks are out where our tank does not block. The Feral has Barkskin (60 s), Survival Instincts (180 s), else Bear Form and Frenzied Regeneration.
Healing: the tank gets the raw healing the reference tank got (3 s bins). The four others get the raw healing a second measured by their mean missing health in
../i1903fc/heal-need.txt (own heals in; Healing Tide and Frenzied Regeneration out), the reference's row for the reference and ours for ours, shared by the square root of the
missing share as measured there; x0.85 and x0.7 of it are the margin. Raid cooldowns: Healing Tide Totem 2.3M over 10 s, Spirit Link Totem 10% less damage and equal shares for 6 s, Rallying Cry 10% more health for 10 s. A member at 0 is dead and stays dead."""
import random, statistics as st, sys
from collections import Counter, defaultdict
from lib import Fight
PACK, RACIALS = True, False      # the carried Terra Rumbler's Rumbling Ward on the others; the reference's own removals (Stoneform, Shadowmeld) on two of three
DRAWS = int(sys.argv[1]) if len(sys.argv) > 1 else 400
POOL = {"Monk": 1465e3, "Druid": 1093e3, "Shaman": 1146e3, "Warrior": 1099e3, "Rogue": 1050e3}
DPS = ["Druid", "Warrior", "Rogue"]; OTHERS = DPS + ["Shaman"]
def heals(boss):
    """{3 s bin: raw healing a second} the tank got, the druid's Frenzied Regeneration, the logged maximum health."""
    f = Fight(boss, 24); tank = defaultdict(float); mx = defaultdict(list); frenzy = defaultdict(float)
    for k in ("HealingF", "DamageTakenF"):
        for e in f.ev[k]:
            if e.get("targetID") in f.spec and e.get("maxHitPoints") and e.get("resourceActor") == 2: mx[f.spec[e["targetID"]]].append((f.t(e), e["maxHitPoints"]))
    for e in f.ev["HealingF"]:
        if e["type"] != "heal" or e.get("targetID") not in f.spec: continue
        v = (e.get("amount", 0) + e.get("overheal", 0)) / 3; i = int(f.t(e) // 3)
        if e["targetID"] == f.tank: tank[i] += v
        elif e["abilityGameID"] == 22842: frenzy[i] += v
    for v in mx.values(): v.sort()
    return tank, mx, frenzy
STAG_LAND = 0.27       # of the staggered damage lands as ticks: 16.5M of 61M at the Sentinel
LEN = {"sent": 224, "nal": 223}
SHARE = {  # (none, own defensive) of ../i1903ey/projection.txt
 "ons": {"Druid": (.18, .11), "Rogue": (.16, .09), "Shaman": (.16, .09), "Warrior": (.16, .14)},
 "maul": {"Druid": (.78, .34), "Rogue": (.66, .48), "Shaman": (.69, .42), "Warrior": (.84, .54)},
 "temp": {"Druid": (.83, .58), "Rogue": (.77, .47), "Shaman": (.70, .39), "Warrior": (.76, .61)},
 "tor": {"Druid": (.84, .59), "Rogue": (.80, .80), "Shaman": (.75, .75), "Warrior": (.90, .62)},
 "fury": {"Druid": (.84, .59), "Rogue": (.84, .65), "Shaman": (.73, .46), "Warrior": (.89, .65)}}
TANK = {"melee": (.30, .19, .63), "ons": (0, .06, .08), "slam": (0, .11, .42), "fury": (0, .25, .46), "temp": (0, .30, .36), "bliz": (0, .32, .38)}   # avoided chance, landed, staggered

def logged(boss, only_adds=False, tank_blocks=True):
    f = Fight(boss, 24); out = []
    names = {"sent": ("Sentinel of Winter", "Fractured Shivercore", "Raging Squall"), "nal": ("Nalorakk", "Echo of Nalorakk", "Zul'jarra")}[boss]
    for e in f.ev["DamageTakenF"]:
        if e["type"] != "damage" or e["targetID"] not in f.spec or not 0 <= f.t(e) <= f.len: continue
        s = f.spec[e["targetID"]]
        if only_adds and s != "Monk" and not PACK: continue
        if only_adds and s != "Monk" and f.name(e.get("sourceID")) in names: continue
        if only_adds and s == "Monk" and not tank_blocks and "Echo" in f.name(e.get("sourceID")) and boss == "nal": continue
        out.append((f.t(e), s, e.get("amount", 0), 0))
    return out

class Def:
    """A member's own defensive as our rows use it: on when a boss hit is due and it is ready."""
    CD = {"Druid": (60, 12), "Rogue": (15, 6), "Shaman": (90, 12), "Warrior": (25, 5)}
    def __init__(s): s.ready = defaultdict(float); s.until = defaultdict(lambda: -1.0)
    def up(s, m, t, kind=""):
        if kind in ("fury", "tor"): return t <= s.until[m]        # an Echo's hit or a Torment tick is no reason for a defensive (`defensive_held`)
        if m == "Druid":
            if t <= s.until[m]: return True
            for k, cd, dur in (("b", 60, 12), ("s", 180, 6)):
                if t >= s.ready[k]: s.ready[k] = t + cd; s.until[m] = t + dur; return True
            return False
        if t <= s.until[m]: return True
        cd, dur = s.CD[m]
        if t < s.ready[m]: return False
        s.ready[m] = t + cd; s.until[m] = t + dur; return True

def ours(boss, rng, fury_swings, tank_blocks, storm_swings, cloak):
    ev = []; d = Def(); n = LEN[boss]
    def tank(t, kind, size):
        av, land, stag = TANK[kind]
        if rng.random() >= av: ev.append((t, "Monk", size * land, size * stag))
    def hit(t, m, kind, size): ev.append((t, m, size * SHARE[kind][m][d.up(m, t, kind)], 0))
    if boss == "nal":
        for k in range(4):
            c = 5 + 65 * k; echoes = 6 if k == 0 else 12
            sw = [c + 50 + x for x in range(0, 10 if k == 0 else 16, 2)] if fury_swings else []
            for t in sw: tank(t, "melee", 2767e3)
            for t in (c + 4, c + 29):
                for m in rng.sample(OTHERS, 3): hit(t, m, "maul", 1556e3)
            for t in (c + 8, c + 33):
                up = {m: d.up(m, t + 8) for m in OTHERS if m != "Warrior"}; up["Warrior"] = True   # Defensive Stance through the window
                for x in (8, 9, 10):
                    for m in OTHERS: ev.append((t + x, m, 2530e3 * SHARE["ons"][m][up[m]], 0))
            for i in range(echoes):
                t = c + 54.4 + i
                if tank_blocks and rng.random() < .57: pass      # 17 of the 30 are the tank's, in its logged hits
                else: hit(t, OTHERS[i % 4] if not tank_blocks else rng.choice(OTHERS), "fury", 544e3)
    else:
        for k in range(4):
            c = 63.1 * k
            if storm_swings:
                for x in (0, 2, 4, 6): tank(c + 54.6 + x, "melee", 2421e3)
            picked = rng.sample(OTHERS + ([] if cloak else ["Monk"]), 3)     # `cloak`: retail's targets (never the tank) and Cloak of Shadows on it
            if cloak and "Rogue" in picked and k % 2 == 0: picked.remove("Rogue"); hit(c + 8, "Rogue", "tor", 544e3)       # Cloak 120 s
            for i, m in enumerate(picked):
                for j in range(1 if RACIALS and k % 2 == 0 else (1, 5, 8)[i]):       # Purify Spirit at once on one, on the next 8 s later, the third runs out
                    if m != "Monk": hit(c + 8 + 2 * j, m, "tor", 544e3)
            for t in (c + 48, c + 57): ev.append((t, rng.choice(["Shaman", "Rogue"]), 467e3 * .65, 0))
            for x in range(9):
                for m in OTHERS: hit(c + 54.6 + x, m, "temp", 311e3)
    return [e for e in ev if e[0] < n] + logged(boss, True, tank_blocks)

NEED = {True: (256e3, 441e3, 616e3, 697e3, 697e3), False: (318e3, 497e3, 584e3, 583e3, 636e3)}      # by mean missing health 0, 15, 30, 45, 60 percent and more

def run(boss, ev, cds, heal, scale=1.0, ref=False, regen=0):
    """Returns (first death or None, lowest share per member)."""
    tank, mx, frenzy = heal; at = {m: 0 for m in POOL}
    ev = sorted(ev); i = 0; cap = dict(POOL); hp = dict(POOL); low = {m: 1.0 for m in hp}; stag = []; t = 0.0; dt = .1; bear = -1.0; charges = 2.0; fr = -1.0; hold = -1.0; marks = [e[0] for e in ev if e[1] == "Druid" and e[2] > 250e3]
    while t < LEN[boss]:
        t += dt; slt = any(a <= t < a + 6 for k, a in cds if k == "SLT"); rc = not ref and any(a <= t < a + 10 for k, a in cds if k == "RC")
        for m in hp:
            if m == "Druid" and regen and t > bear and any(0 < x - t <= 1.0 for x in marks) and sum(e[2] for e in ev[i:i + 40] if e[1] == m and e[0] - t < 1.4) > POOL[m] * (.8 if regen < 1 else .2 if hp[m] < POOL[m] * .6 else .6):
                bear = t + 2.5; hold = t + .9      # Bear Form ahead of the hit, Frenzied Regeneration on the next global cooldown
            new = POOL[m] * (1.1 if rc else 1.0) * (1.25 if m == "Druid" and t < bear else 1.0)
            if ref:
                q = mx[m]
                while at[m] + 1 < len(q) and q[at[m] + 1][0] <= t + .3: at[m] += 1
                new = q[at[m]][1]
            if new != cap[m]: hp[m] *= new / cap[m]; cap[m] = new
        while i < len(ev) and ev[i][0] <= t:
            _, m, l, s = ev[i]; i += 1
            hp[m] -= l * (.9 if slt and not ref else 1)
            if s: stag.append([t + 10, s * STAG_LAND / 100])
        hp["Monk"] -= sum(v for e, v in stag); stag = [x for x in stag if x[0] > t]
        for m in hp:
            low[m] = min(low[m], hp[m] / cap[m])
            if hp[m] <= 0: return (round(t, 1), m, round(ev[i - 1][2] / 1e3)), low
        b = int(t // 3); charges = min(2.0, charges + dt / 24)
        if ref: hp["Druid"] = min(cap["Druid"], hp["Druid"] + frenzy[b] * dt)
        elif regen >= 1 and charges >= 1 and t > fr and ((bear > t > hold) or (regen > 1 and hp["Druid"] < cap["Druid"] * .5)): charges -= 1; fr = t + 4
        if not ref and t < fr: hp["Druid"] = min(cap["Druid"], hp["Druid"] + cap["Druid"] * .115 * dt)
        hp["Monk"] = min(cap["Monk"], hp["Monk"] + tank[b] * scale * dt)
        miss = {m: 1 - hp[m] / cap[m] for m in OTHERS}; mean = sum(miss.values()) / 4; root = sum(v ** .5 for v in miss.values() if v > 0)
        if root:
            h = NEED[ref][sum(mean >= x for x in (.15, .30, .45, .60))] * scale * dt
            for m in OTHERS: hp[m] = min(cap[m], hp[m] + h * max(miss[m], 0) ** .5 / root)
        if any(a <= t < a + 10 for k, a in cds if k == "HTT"):
            for m in hp: hp[m] = min(cap[m], hp[m] + 2.3e6 / 5 / 10 * dt)
        if slt:
            s = sum(hp.values()) / sum(cap[m] for m in hp)
            for m in hp: hp[m] = cap[m] * s
    return None, low

def report(boss, name, flags, regen, H, scales):
    for scale in scales:
        rng = random.Random(1903); first = Counter(); n = 0; lows = defaultdict(list); when = []
        for _ in range(DRAWS):
            dd, low = run(boss, ours(boss, rng, *flags), PLAN[boss], H, scale, False, regen)
            for m, v in low.items(): lows[m].append(v)
            if dd: n += 1; first[dd[1]] += 1; when.append(dd[0])
        b = Counter(int(x // 10) * 10 for x in when)
        print(f"  {name}, healing x{scale}: fights with a death {n / DRAWS:.0%}, first {dict(first)}, when {dict(b.most_common(5))}, median lowest", {m: f"{st.median(v):.0%}" for m, v in lows.items()}, flush=True)

if __name__ == "__main__":
    REF = {"sent": [("HTT", 12), ("RC", 140)], "nal": [("SLT", 20), ("HTT", 48), ("RC", 203), ("SLT", 214)]}
    PLAN = {"sent": [("SLT", 52.6), ("RC", 52.6), ("HTT", 115.7)], "nal": [("SLT", 18), ("RC", 18), ("HTT", 43), ("SLT", 211), ("RC", 211), ("HTT", 183)]}
    for boss in ("sent", "nal"):
        print(f"== {boss}"); H = heals(boss)
        for scale in (1.0, .9, .8):
            d, low = run(boss, logged(boss), REF[boss], H, scale, True); print(f"  reference, its logged hits, healing x{scale}: first death {d}, lowest", {m: f"{v:.0%}" for m, v in low.items()})
        rows = [("before", (True, False, True, False), .5), ("+ bosses hold still", (False, False, False, False), .5), ("+ the tank blocks Echoes, Torment targets and Cloak", (False, True, False, True), .5),
                ("+ Frenzied Regeneration after Bear Form (i1903fc)", (False, True, False, True), 1), ("+ also in Cat Form at half health", (False, True, False, True), 2)]
        for name, flags, regen in rows:
            report(boss, name, flags, regen, H, (1.0, .85))
        if boss == "sent":
            last = (False, True, False, True)
            PACK = False; report(boss, "all of these, without the carried pack's Rumbling Ward", last, 2, H, (1.0, .85))
            PACK = True; RACIALS = True; report(boss, "all of these, with the pack, the reference's own removals of Torment", last, 2, H, (1.0, .85))
            PACK = False; report(boss, "both", last, 2, H, (1.0, .85)); PACK = True; RACIALS = False
