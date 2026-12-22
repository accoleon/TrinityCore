#!/usr/bin/env python3
"""The Sentinel at +24 by ../i1903fh/replay.py's model (hits, healing rule, raid cooldowns), each change of this run alone and together. replay.py [DRAWS]

What differs from i1903fh's `ours`: a Glacial Torment is given out and answered inside the walk, not drawn beforehand, so the dispel order reads the members' health and the
defensives their cooldowns. The shares left of a tick are measured in the five logs (torment-members.txt): Warrior 0.90, in Spell Reflection 0.72, Die by the Sword 0.62; Defensive
Stance x0.85 and Barkskin x0.80, Survival Instincts x0.50, Astral Shift x0.60 from their spell data. Frenzied Regeneration has ONE charge in 36 s (SpellCategory 1568, tried on the server);
i1903fh gave it two in 24 s. PACK: the ward pulses 1296519 of the reference's left-over Terra Rumbler: all of them, those of the first 20 s (it is struck first), or none.
KEY scales every hit by 1.1 a level from +24 (the ticks of the five logs: 390, 429, 472, 519, 571k)."""
import random, statistics as st, sys
from collections import Counter, defaultdict
sys.path.insert(0, "../i1903fh")
import replay as fh
from lib import Fight
DRAWS = int(sys.argv[1]) if len(sys.argv) > 1 else 200
POOL, OTHERS, N = fh.POOL, fh.OTHERS, fh.LEN["sent"]
F = Fight("sent", 24)
WARD, REST = [], []
for e in F.ev["DamageTakenF"]:
    if e["type"] != "damage" or e["targetID"] not in F.spec or not 0 <= F.t(e) <= N: continue
    s = F.spec[e["targetID"]]
    if s == "Monk": REST.append((F.t(e), s, e.get("amount", 0), 0))
    elif F.name(e.get("sourceID")) not in ("Sentinel of Winter", "Fractured Shivercore", "Raging Squall"): (WARD if e["abilityGameID"] == 1296519 else REST).append((F.t(e), s, e.get("amount", 0), 0))
BASE = {"Druid": .84, "Rogue": .80, "Shaman": .75, "Warrior": .90}
def fight(rng, heal, scale, pack, key, order, defend, stance, cat, cds):
    """order: the member with the least left first, else the first found; defend: Die by the Sword, Barkskin, Astral Shift at the start of a Torment that leaves 25% or less;
    stance: Defensive Stance while a Torment takes 60% or more; cat: Frenzied Regeneration in Cat Form at half health. Returns (time, member) of the first death or None, and the lows."""
    k0 = 1.1 ** (key - 24); d = fh.Def(); tank = heal[0]
    ev = [(t, m, a, b, "") for t, m, a, b in REST] + [(t, m, a, b, "") for t, m, a, b in WARD if pack == "all" or (pack == "first" and t < 20)]
    for k in range(4):
        c = 63.1 * k
        for t in (c + 48, c + 57): ev.append((t, rng.choice(["Shaman", "Rogue"]), 467e3 * .65, 0, ""))
        for x in range(9):
            for m in OTHERS: ev.append((c + 54.6 + x, m, 311e3, 0, "temp"))
        ev.append((c + 8, None, k, 0, "torment"))
    ev = sorted((e for e in ev if e[0] < N), key=lambda e: e[0]); i = 0
    hp, cap, low, stag, on = dict(POOL), dict(POOL), {m: 1.0 for m in POOL}, [], {}
    t = 0.0; dt = .1; cure = 0.0; cloak = 0.0; up = defaultdict(lambda: -1.0); ready = defaultdict(float); fr = -1.0; frReady = 0.0; torn = {}
    def tick(m, t):
        s = BASE[m]
        if m == "Warrior":
            if t >= ready["reflect"]: ready["reflect"] = t + 25; up["reflect"] = t + 5      # the row in place: ahead of a hit of a quarter of its health
            if t < up["reflect"]: s *= .8
            if t < up["dbts"]: s *= .69
            if stance and m in torn and torn[m] >= 60: s *= .85
        elif t <= d.until[m]: s *= {"Druid": .8, "Shaman": .6, "Rogue": 1.0}[m]
        return 544e3 * k0 * s
    while t < N:
        t += dt; slt = any(a <= t < a + 6 for k, a in cds if k == "SLT"); rc = any(a <= t < a + 10 for k, a in cds if k == "RC")
        for m in hp:
            new = POOL[m] * (1.1 if rc else 1.0)
            if new != cap[m]: hp[m] *= new / cap[m]; cap[m] = new
        def hurt(m, v):
            hp[m] -= v * (.9 if slt else 1); low[m] = min(low[m], hp[m] / cap[m])
        while i < len(ev) and ev[i][0] <= t:
            _, m, a, b, kind = ev[i]; i += 1
            if kind == "torment":
                for x in rng.sample(OTHERS, 3): on[x] = t      # the ticks land at once and every 2 s
                if "Rogue" in on and t >= cloak: cloak = t + 120; hurt("Rogue", tick("Rogue", t)); on.pop("Rogue")
                left = {x: hp[x] / cap[x] * 100 - 9 * tick(x, t) / cap[x] * 100 for x in on}; torn = {x: hp[x] / cap[x] * 100 - v for x, v in left.items()}
                queue = sorted(on, key=left.get) if order else list(on); at = max(cure, t + .7); gone = {}
                for x in queue:
                    if at < t + 16: gone[x] = at; at += 8.5; cure = at
                for x in list(on):
                    end = gone.get(x, t + 16.1); on[x] = [t, end]
                    loss = sum(tick(x, t) for j in range(9) if 2 * j < end - t)
                    if defend and (hp[x] + 150e3 * (end - t) - loss) / cap[x] <= .25:
                        if x == "Warrior" and t >= ready["dbts"]: ready["dbts"] = t + 120; up["dbts"] = t + 8
                        elif x in ("Druid", "Shaman") and t > d.until[x] and t >= d.ready["b" if x == "Druid" else x]: d.ready["b" if x == "Druid" else x] = t + (60 if x == "Druid" else 90); d.until[x] = t + 12
            elif kind == "temp": hurt(m, a * k0 * fh.SHARE["temp"][m][d.up(m, t)])
            else:
                hurt(m, a * k0)
                if b: stag.append([t + 10, b * k0 * fh.STAG_LAND / 100])
        for x in list(on):
            if t >= on[x][1] or t > on[x][0] + 16.05: on.pop(x); torn.pop(x, None)
            elif t >= on[x][0]: hurt(x, tick(x, t)); on[x][0] += 2
        hp["Monk"] -= sum(v for e, v in stag); stag = [x for x in stag if x[0] > t]
        for m in hp:
            low[m] = min(low[m], hp[m] / cap[m])
            if hp[m] <= 0: return (round(t, 1), m), low
        if cat and t >= frReady and hp["Druid"] < cap["Druid"] * .5: frReady = t + 36; fr = t + 4
        if t < fr: hp["Druid"] = min(cap["Druid"], hp["Druid"] + cap["Druid"] * .115 * dt)
        hp["Monk"] = min(cap["Monk"], hp["Monk"] + tank[int(t // 3)] * scale * dt * k0)     # the tank is not in question: its logged healing follows its logged hits
        miss = {m: 1 - hp[m] / cap[m] for m in OTHERS}; mean = sum(miss.values()) / 4; root = sum(max(v, 0) ** .5 for v in miss.values())
        if root:
            h = fh.NEED[False][sum(mean >= x for x in (.15, .30, .45, .60))] * scale * dt
            for m in OTHERS: hp[m] = min(cap[m], hp[m] + h * max(miss[m], 0) ** .5 / root)
        if any(a <= t < a + 10 for k, a in cds if k == "HTT"):
            for m in hp: hp[m] = min(cap[m], hp[m] + 2.3e6 / 5 / 10 * dt)
        if slt:
            s = sum(hp.values()) / sum(cap[m] for m in hp)
            for m in hp: hp[m] = cap[m] * s
    return None, low
PLAN = [("SLT", 52.6), ("RC", 52.6), ("HTT", 115.7)]
EARLY = [("HTT", 9.0), ("SLT", 52.6), ("RC", 52.6), ("HTT", 142.0)]       # Healing Tide on the first Torment, back (133 s) after the second Tempest
def cell(job):
    name, scale, a = job; rng = random.Random(1903); heal = fh.heals("sent"); n = 0; who, when = Counter(), Counter(); lows = defaultdict(list)
    for _ in range(DRAWS):
        dead, low = fight(rng, heal, scale, *a)
        for m, v in low.items(): lows[m].append(v)
        if dead: n += 1; who[dead[1]] += 1; when[int(dead[0] // 10) * 10] += 1
    return f"  {name:<62} x{scale:<5} {n / DRAWS:5.0%}  {dict(who.most_common())} at {dict(when.most_common(4))}  median lowest " + " ".join(f"{m} {st.median(v):.0%}" for m, v in lows.items() if m != "Monk")
if __name__ == "__main__":
    from multiprocessing import Pool
    off = (False, False, False, False); al = (True, True, True, True); rows = []
    for pack in ("all", "none"):
        for name, x, cds in [("before", off, PLAN), ("least left dispelled first", (True, False, False, False), PLAN), ("defensives at the start of a lost Torment", (False, True, False, False), PLAN),
                             ("Defensive Stance through a Torment", (False, False, True, False), PLAN), ("Frenzied Regeneration in Cat Form", (False, False, False, True), PLAN), ("all four", al, PLAN),
                             ("all four, Healing Tide on the first Torment", al, EARLY)]:
            rows.append((f"ward {pack}: {name}", pack, 24, *x, cds))
    rows.append(("ward of the first 20 s (Rumbler struck first): before", "first", 24, *off, PLAN)); rows.append(("ward of the first 20 s (Rumbler struck first): all four", "first", 24, *al, PLAN))
    for key in range(20, 24):
        for pack in ("all", "none"): rows.append((f"+{key}, ward {pack}: all four", pack, key, *al, PLAN))
    jobs = [(r[0], s, r[1:]) for r in rows for s in (1.0, .85)] + [(r[0], .7, r[1:]) for r in rows if "none" in r[0] and ("before" in r[0] or r[0].endswith("four"))] + [(r[0], .7, r[1:]) for r in rows if r[1] == "all" and r[2] < 24]
    print(f"{DRAWS} draws a row; healing factor, fights with a death, who, when")
    with Pool() as p:
        for line in p.imap(cell, jobs): print(line, flush=True)
