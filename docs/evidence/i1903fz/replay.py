#!/usr/bin/env python3
"""../i1903ft/replay.py with the mushrooms and Bonespikes walked out (soak.py, argument `walk`), 17% for Rallying Cry as before and healing cut to a third past 40 yd of the healer.
../i1903fj/replay.py with the members' talents as the logs have them (`fix`, README.md section 2) and the defensive rules of this branch (`own`).
The Hoardmonger at +24 from the pull to its death, replayed 1000 times: the health of the four members other than the tank under our script's
schedule (schedule.py `new` at the boss health curve of 26582959), their defensives chosen by rules each half second.  The assumptions are in
README.md.  usage: replay.py kills.json [N]      (numpy)"""
import json, os, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.join(HERE, "..", "i1903fc"), os.path.join(HERE, "..", "i1903fj")]
from soak import Soak
from schedule import curve, logged, script
from spores import touches
M = ["Resto", "Feral", "Arms", "Outlaw"]; R, F, A, O = range(4); DT = 0.1
SPEC = {"Restoration": R, "Feral": F, "Arms": A, "Outlaw": O}
BELLOW, BTICK, SUPPLY, SPORE, SPIKE = 1241e3, 219e3, 732e3, 148e3, 148e3      # +24, before mitigation
HP = np.array([1146e3, 1041e3, 1099e3, 1050e3])                                 # with Ancestral Vigor
SHARE = {"bellow": [.75, .83, .76, .82], "supply": [.75, .86, .80, .82], "spore": [.66, .85, .85, .80], "spike": [.75, .84, .77, .78]}
# one member's raw healing by its own missing health at that moment (0, 5, 15, 30, 45, 60% and more), k/s, its own healing in; the second row holds
# in the 4 s before a bellow lands (heal_model.py; cells under 2 s take the first row, or the nearest cell)
REF = [[48, 93, 111, 146, 217, 318], [56, 139, 266, 266, 266, 318]]; OURS = [[66, 109, 127, 144, 153, 213], [71, 113, 127, 144, 153, 213]]
# ours without Strike for the Heart 458724, which healed the Feral for 5% of its health at every attack in the recorded pulls (ours_table.py)
CLEAN = [[52, 95, 121, 138, 144, 203], [57, 100, 121, 138, 144, 203]]
NEED = {"ref": REF, "ours": OURS}
EDGE = (.05, .15, .30, .45, .60); SWING = np.array([1.0, .63, .63, .60, .58, .40])      # the swings of a 2 s stretch by missing health
# name: (member, factor on damage, seconds, recovery)
OWN = {"Barkskin": (F, .80, 8, 60), "Survival Instincts": (F, .50, 6, 180), "Die by the Sword": (A, .70, 8, 120), "Astral Shift": (R, .60, 12, 120)}
TIDE, SLT, RALLY, VESSEL = 120, 180, 180, 120
OAKSKIN = {"Barkskin": .70, "Survival Instincts": .40}; FUR = 200e3                      # Oakskin 449191; Matted Fur 385786, one absorb each
CASTS = [("Barkskin", 8.5), ("Barkskin", 119), ("Barkskin", 199), ("Survival Instincts", 51), ("Die by the Sword", 8), ("Die by the Sword", 136), ("Astral Shift", 9), ("Astral Shift", 175)]
REF_BEAR = [(60.7, 62), (78, 82), (95.8, 99.5), (135.8, 139), (176.2, 180), (216.2, 221)]; REF_REGEN = [60.7, 79, 136, 177, 217]

def quantiles():                                                        # of the gamma swings, from a fixed sample
    g = np.random.default_rng(7); return np.array([np.quantile(g.gamma(1 / c ** 2, c ** 2, 200000), (np.arange(1000) + .5) / 1000) for c in SWING])
QUANT = quantiles()

def replay(side, casts, dur, n, bear="none", floor=.35, reflect=1, need=None, soak="current", cure="current", logs=None, seed=1, raid=None, swing=1.0, shift=None, one=False, fix=True, own=None, walk=None):
    """`side` ref: the reference's own cast times. ours: rules. `bear`: none, bellow (Bear Form and Frenzied Regeneration at a bellow with no
    other defensive), last (and at any other hit projected to leave the druid under a quarter of its health with none ready), first (before
    Survival Instincts at any hit but a bellow). `floor`: a last defensive is spent on a hit other than a bellow when the member is projected
    under this share. `reflect`: 1 the first Spoiled Supplies aimed at the Arms each channel, 2 one of the third wave (ours presses it at the bellow and has it back for the later throws). `logs`: the kill's own damage events."""
    rng = np.random.default_rng(seed); near = lambda t, a: abs(t - a) < DT / 2
    hits = [t + 3 for t, a in casts if a == "bellow"]; sup = [t for t, a in casts if a == "supplies"]; piles = [t for t, a in casts if a == "pile"]
    waves = [a + w + .5 for a in sup for w in (1.1, 3.3, 5.5)]; dmg = {}
    def add(t, kind, v): dmg.setdefault(int(round(t / DT)), []).append((kind, v))
    size = lambda: rng.uniform(.96, 1.02, (n, 4))
    if logs:
        for e in logs["taken"]:
            m = SPEC.get(logs["players"].get(str(e["targetID"]), "").split("-")[-1])
            if m is not None and 0 <= e["t"] < dur and e.get("amount"): v = np.zeros((n, 4)); v[:, m] = e["amount"]; add(e["t"], "logged", v)
    else:
        for a in hits:
            add(a, "bellow", BELLOW * size())
            for k in range(1, 11): add(a + k, "bellow", BTICK * size())
        for a in sup:
            shield = np.ones(n, bool)
            for w in (1.1, 3.3, 5.5):
                pick = (np.argsort(rng.random((n, 5)), axis=1).argsort(axis=1) < 3)[:, :4] * 1.0
                if reflect == 1 or (reflect == 2 and w == 5.5): sent = (pick[:, A] > 0) & shield; pick[sent, A] = 0; shield &= ~sent
                add(a + w + .5, "supply", SUPPLY * size() * pick)
        if not one and walk is None:
            for t, m, v in touches(rng, n, sup, piles[2] if len(piles) == 3 else 1e9, soak, cure): add(t, "spore", SPORE * v[:, None] * (np.arange(4) == m))
        for t in np.arange(rng.uniform(10, 25), dur, 25) if walk is None else ():
            if piles and t > piles[0]: add(t, "spike", SPIKE * (np.arange(4) == rng.integers(0, 4, n)[:, None]))
    hp = np.tile(HP, (n, 1)); alive = np.ones((n, 4), bool); dead = np.full((n, 4), np.inf); potion = np.ones((n, 4), bool); cause = {}; low = []
    ready = {k: np.zeros(n) for k in OWN}; until = {k: np.zeros(n) for k in OWN}; bear_to = np.zeros(n); regen_to = np.zeros(n); regen_ready = np.zeros(n); vial_ready = np.zeros(n)
    vial_to = np.zeros(n); vessel = np.zeros((n, 4)); mxold = np.ones((n, 4)); used = {}; tide, slt, rally = [], [], []
    fur = np.zeros(n); fur_to = np.zeros(n); wind = np.zeros(n); half = np.zeros((n, 4)); bear_at = np.full(n, -99.); honed = np.zeros(n)
    own = own or {}; barrier = [34] if side == "ref" else []
    if side != "ref":                                           # `raid_damage_ms` 2.5 to 8 s, never the opening
        for a in hits[1:]:
            if not barrier or a - 5 >= barrier[-1] + VESSEL: barrier.append(a - 5)
    if side == "ref": tide, slt, rally = [52, 220], [137], [50]
    elif raid is not None: tide, slt, rally = [[hits[i] - .8 for i in w] for w in raid]
    else:                                                       # the plan: none at the first bellow, two at the second, one at each later one that finds one
        free = dict(tide=0, rally=0, slt=0)
        for i, a in enumerate(hits[1:]):
            k = 0
            for what, cd, to in (("tide", TIDE, tide), ("rally", RALLY, rally), ("slt", SLT, slt)):
                if k < (2 if i == 0 else 1) and a >= free[what]: to.append(a - .8); free[what] = a + cd; k += 1
    def use(name, mask, t):
        m, _, dur_, cd = OWN[name]; mask = mask & (ready[name] <= t) & alive[:, m]
        ready[name][mask] = t + cd; until[name][mask] = t + dur_
        if fix and m == F: fur[mask] = FUR; fur_to[mask] = t + 8
        if mask.any(): used[name, 5 * round(t / 5)] = used.get((name, 5 * round(t / 5)), 0) + int(mask.sum())
        return mask
    def to_bear(mask, t, regen=True):
        mask = mask & alive[:, F]; bear_at[mask] = t; bear_to[mask] = np.maximum(bear_to[mask], t + 2.5); g = mask & (regen_ready <= t) & regen; regen_to[g] = t + (4 if fix else 5); regen_ready[g] = t + 36
        if mask.any(): used["Bear Form", 5 * round(t / 5)] = used.get(("Bear Form", 5 * round(t / 5)), 0) + int(mask.sum())
    cap = HP * mxold; W = Soak(np.random.default_rng(seed + 100), n, sup, piles, **walk) if walk is not None and not one else None
    if W: W.share = SPORE * np.array(SHARE['spore']) / HP; HITS = np.array(sorted(hits)); W.hits = sorted(hits)
    for s in range(int(dur / DT)):
        t = s * DT
        if side == "ref":
            for name, at in CASTS:
                if near(t, at): use(name, np.ones(n, bool), t)
            for a, b in REF_BEAR:
                if near(t, a): bear_to[:] = b; bear_at[:] = t
            for a in REF_REGEN:
                if near(t, a): regen_to[:] = t + 4
            if any(near(t, a) for a in (103, 138, 178, 219)): vial_to[:] = t + 4
            if near(t, 34) and not fix: vessel[:] = 400e3 if not logs else 0
            if near(t, 54) and not fix: vessel[:] = 0
        else:
            for a in hits:                                           # the cast is known for 3 s: one defensive a member, a second ahead
                if near(t, a - .8):
                    i = hits.index(a) + 1; yes = np.ones(n, bool)
                    if "plan" in own: got = np.zeros(n, bool); [use(k, yes, t) for k in own["plan"] if ("bellow", i) in own["plan"][k]]
                    else: got = use("Barkskin", yes, t); got |= use("Survival Instincts", ~got, t)
                    if "bear" in own: to_bear(yes, t, False)
                    elif bear != "none": to_bear(~got, t)
                    use("Die by the Sword", yes, t) if "Die by the Sword" not in own.get("plan", ()) else None
                    if "Astral Shift" not in own.get("plan", ()) and (shift is None or hits.index(a) in shift): use("Astral Shift", np.ones(n, bool), t)
                if "regen" in own and near(t, a + .5): g = alive[:, F] & (hp[:, F] <= own["regen"] * cap[:, F]) & (regen_ready <= t); regen_to[g] = t + 4; regen_ready[g] = t + 36
                if near(t, a + 1): g = vial_ready <= t; vial_to[g] = t + 4; vial_ready[g] = t + 120
            if "cat" in own and s % 5 == 0: g = alive[:, F] & (hp[:, F] <= own["cat"] * cap[:, F]) & (regen_ready <= t) & (regen_to <= t) & (bear_at < t - 2); regen_to[g] = t + 4; regen_ready[g] = t + 36
            for a in sup:
                if "plan" in own and near(t, round(a + own.get("at", 1.3), 1)): [use(k, np.ones(n, bool), t) for k in own["plan"] if ("supplies", sup.index(a) + 1) in own["plan"][k]]
            if s % 5 == 0 and any(a - .5 < t < a + 7 for a in sup):  # Spoiled Supplies: each wave still to come hits a member with 3 in 5
                left = sum(1 for w in waves if t <= w < t + 6)
                proj = (hp - .6 * left * SUPPLY * np.array(SHARE["supply"]) + 100e3 * 2.2 * left) / (HP * mxold)
                stands = {k: until[k] > t for k in OWN}
                last = proj[:, F] <= floor; none = ~(stands["Barkskin"] | stands["Survival Instincts"]) & (bear_to <= t)
                if bear == "first": to_bear(last & none & (regen_ready <= t), t); none &= bear_to <= t
                soon = proj[:, F] <= (own["near"] if "near" in own else .10 if bear == "first" else floor)
                if "release" in own: use("Barkskin", (proj[:, F] <= own.get("near", 0)) & none & (left > 0) & (hp[:, F] <= own["release"] * cap[:, F]), t)
                got = use("Survival Instincts", soon & none & (left > 0) & (hp[:, F] <= own.get("release", 9) * cap[:, F]), t)
                if bear in ("last", "first"): to_bear((proj[:, F] <= .25) & none & ~got & (left > 0), t)
                for name, m in (("Die by the Sword", A), ("Astral Shift", R)):
                    if name != "Astral Shift" or shift is None: use(name, (proj[:, m] <= (own.get("near", 0) if "release" in own else floor)) & (left > 0) & (hp[:, m] <= own.get("release", 9) * cap[:, m]), t)
        f = np.ones((n, 4)); mx = np.ones((n, 4))
        for k, (m, v, _, _) in OWN.items(): f[until[k] > t, m] *= OAKSKIN.get(k, v) if fix else v
        if fix and not logs:
            if s % 300 == 0: wind[:] = 69e3
            if any(near(t, a) for a in barrier): half[:] = 398e3
            if any(near(t, a + 20) for a in barrier): half[:] = 0
            fur[fur_to <= t] = 0
        if any(a - 1 <= t < a + 11 for a in hits) or any(a <= t < a + 7 for a in sup): f[:, O] *= .60       # Feint
        stance = any(a - 1 <= t < a + 5 for a in hits); f[(until["Die by the Sword"] <= t) & stance, A] *= .85  # Defensive Stance
        for a in slt:
            if a <= t < a + 6: f *= .85
        for a in rally:
            if a <= t < a + 10: mx *= 1.17
        
        if not fix: mx[bear_to > t, F] *= 1.4
        else:                                                   # Bear Form a quarter, Ursine Vigor 15% for 4 s, Wildshape Mastery four fifths for 6 s in Cat Form, Fount of Strength 10%
            since = t - bear_at; mx[:, F] *= np.where(since < 2, 1.25, np.where(since < 8, 1.2, 1)) * np.where(since < 4, 1.15, 1) * np.where(regen_to > t, 1.1, 1)
        hp *= mx / mxold; mxold = mx; cap = HP * mx
        far = np.zeros((n, 4), bool); area = []
        if W:
            nxt = HITS[(HITS > t) & (HITS < t + 12)]; k_, b_, u_, p_ = W.step(t, hp / cap, alive, (BELLOW * np.array(SHARE['bellow']) / HP * .8) if len(nxt) else 0.)
            area.append(("spore", SPORE * k_ * W.r.uniform(.98, 1.02, (n, 4))))
            if b_.any(): area.append(("spike", SPORE * 1.1 * b_))
            if u_.any(): area.append(("spore", 1111e3 * u_[:, None] * np.ones((n, 4))))
            far = np.hypot(*(p_[:, :4] - p_[:, :1]).transpose(2, 0, 1)) > W.cfg.get('heal_yd', 40)
        for kind, v in [x for x in dmg.get(s, []) + area if not W or x[0] not in W.cfg.get('no', ())]:
            if kind != "logged":
                v = v * np.array(SHARE[kind]) * (f if kind != "spike" else 1); b = np.minimum(vessel, v); vessel -= b; v = v - b
                if fix:
                    if stance and kind == "bellow": v[:, A] = np.where((until["Die by the Sword"] <= t) & (v[:, A] > .3 * cap[:, A]), v[:, A] * .85, v[:, A])   # Stance Mastery
                    b = np.minimum(half, v / 2); half -= b; v = v - b; b = np.minimum(fur, v[:, F]); fur -= b; v[:, F] -= b; b = np.minimum(wind, v[:, R]); wind -= b; v[:, R] -= b
            hp -= v; died = alive & (hp <= 0); dead[died] = t; alive &= ~died
            for m in range(4):
                if died[:, m].any(): cause[M[m], kind, round(t)] = cause.get((M[m], kind, round(t)), 0) + int(died[:, m].sum())
        drink = alive & potion & (hp < .30 * cap); hp += drink * 522e3; potion &= ~drink
        if s % 20 == 0: draw = rng.random((n, 4))
        k = np.digitize(1 - hp / cap, EDGE); table = np.array(need or NEED[side])[1 if any(h - 4 <= t < h for h in hits) else 0]
        give = table[k] * 1e3 * QUANT[k, np.minimum((draw * 1000).astype(int), 999)] ** swing + (52e3 if any(a <= t < a + 10 for a in tide) else 0)
        if fix:                                                 # Verdant Heart; Well-Honed Instincts: Frenzied Regeneration under 40%, once in 120 s
            give[:, F] *= np.where((regen_to > t) | (until["Barkskin"] > t), 1.2, 1)
            g = alive[:, F] & (hp[:, F] < .4 * cap[:, F]) & (honed <= t) & (not logs); honed[g] = t + 120; regen_to[g] = np.maximum(regen_to[g], t + 4)
        hp += give * DT * np.where(alive[:, R:R + 1] & ~far, 1, .35)         # with the healer dead: their own healing, about a third
        hp[:, F] += (.106 * cap[:, F] if fix else 155e3) * DT * (regen_to > t); hp[:, O] += 66e3 * DT * (vial_to > t)
        hp = np.where(alive, np.minimum(hp, cap), 0)
        if any(near(t, h + .2) for h in hits): low.append((t, [np.median(x[a]) if a.any() else 0 for x, a in zip((hp / cap).T, alive.T)]))
    replay.stats = W.stats if W else None
    return dead, cause, low, used


def chain(times, cd, taken):
    """The rule of `BotDefensivePlan::PlanFight`: from the last window back, each window at least the cooldown before the one after it."""
    out, last = [], None
    for key, t in sorted(times.items(), key=lambda x: -x[1]):
        if key not in taken and (last is None or t + cd <= last): out.append(key); last = t
    return out[::-1]

def fight_plan(casts, dur, first=("supplies",)):
    """Each member's defensives over the fight, on the `first` windows: Spoiled Supplies, which nothing without a cooldown answers."""
    count, at = {}, {}
    for t, a in casts:
        if a in ("bellow", "supplies"):
            count[a] = count.get(a, 0) + 1; w = t + 3 - .8 if a == "bellow" else t + 1.3
            if w + 2 < dur: at[a, count[a]] = w
    plan = {}; taken = set()
    for name, cd in (("Barkskin", 60), ("Survival Instincts", 180)):
        plan[name] = chain({k: v for k, v in at.items() if k[0] in first}, cd, taken); taken |= set(plan[name])
    for name in ("Die by the Sword", "Astral Shift"): plan[name] = chain({k: v for k, v in at.items() if k[0] in first}, 120, set())
    return plan
