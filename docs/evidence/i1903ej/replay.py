#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""replay.py before|after [MIN] [MAX] - at every filler cast (Cleave, Execute, Overpower, Mortal Strike, Heroic Strike, Slam) of the five
cached Arms players with MIN to MAX targets (default 3-99): the state read from the log and the ability our 71_arms.dsl rows would
choose there. The rows are transcribed in choose(), `after` with this run's order. No filler cast falls inside a Bladestorm: its
seconds are unavailable to both sides and are no decision here.

State: Rage from the cast; Sudden Death, Master of Warfare and Tactician from the buff list of the warrior's nearest damage event at
or before the cast (a list has no stack counts, so the rows that ask for two Sudden Death or three Collateral Damage are not told
apart); the pack's health from the damage events of the last 2.5 s; Cleave (4.5 s) and Mortal Strike (6 s) from their last cast at the
haste of the melee swings, Cleave also ready for two casts after Colossus Smash (Crushing Combo); Overpower's two charges from a
12 s hasted recharge plus one per Tactician. An ability the player cast is taken as ready."""
import bisect, statistics, sys
from collections import Counter, defaultdict
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from arms_lib import *

WHICH = sys.argv[1]
MIN, MAX = (int(x) for x in (sys.argv[2:4] + ["3", "99"][len(sys.argv[2:4]):]))
FILL = {"Cleave", "Execute", "Overpower", "Mortal Strike", "Heroic Strike", "Slam"}


def choose(s):
    r = s["rage"]
    if s["sd"]:
        return "Execute"
    if s["ready"]["Cleave"] and r >= 200:
        return "Cleave"
    if s["ready"]["Overpower"]:
        return "Overpower"
    if WHICH == "after" and s["ready"]["Mortal Strike"] and r >= 300:
        return "Mortal Strike"
    if s["low"] and r >= 200:
        return "Execute paid"
    if s["ready"]["Mortal Strike"] and r >= 300:
        return "Mortal Strike"
    return "nothing"


pairs, state = Counter(), defaultdict(Counter)
for sel in REFS:
    S = ref_side(sel)
    tc = target_counts(S.dmg)
    dt = [d[0] for d in S.dmg]
    sw = [d[0] for d in S.dmg if d[1] == "melee"]
    last = {"Cleave": -99, "Mortal Strike": -99}
    combo, charges, seen, tact = 0, 2.0, 0.0, False
    for t, name, spell, x in S.casts:
        k = bisect.bisect_right(dt, t + .02) - 1
        gaps = [b - a for a, b in zip(sw, sw[1:]) if t - 15 < b <= t + 5 and 1 < b - a < 4]
        haste = 3.6 / statistics.median(gaps) if gaps else 1.35
        buffs = {int(b) for b in (S.dmg[k][6].get("buffs") or "").split(".") if b} if k >= 0 and t - dt[k] < 1.5 else set()
        charges = min(2, charges + (t - seen) * haste / 12); seen = t
        if 199854 in buffs and not tact:
            charges = min(2, charges + 1)
        tact = 199854 in buffs
        if name in FILL and MIN <= tc.get(int(t), 0) <= MAX and buffs:
            hp, j = {}, k
            while j >= 0 and t - dt[j] < 2.5:
                e = S.dmg[j][6]
                if e.get("maxHitPoints") and S.dmg[j][4] not in hp:
                    hp[S.dmg[j][4]] = 100 * e["hitPoints"] / e["maxHitPoints"]
                j -= 1
            ref = name if name != "Execute" else ("Execute" if x["cost"] == 0 else "Execute paid")
            s = {"rage": x["rage"], "sd": ref == "Execute" or 52437 in buffs, "mow": 1269391 in buffs,
                 "low": ref == "Execute paid" or any(0 < v < 35 for v in hp.values()),
                 "ready": {"Cleave": combo > 0 or t - last["Cleave"] > 4.5 / haste - .15,
                           "Mortal Strike": t - last["Mortal Strike"] > 6 / haste - .15, "Overpower": charges >= .97}}
            if name in s["ready"]:
                s["ready"][name] = True
            pairs[ref, choose(s)] += 1
            state[ref]["n"] += 1
            for key, v in (("Sudden Death up", s["sd"]), ("Cleave ready", s["ready"]["Cleave"]), ("Overpower ready", s["ready"]["Overpower"]),
                           ("Mortal Strike ready", s["ready"]["Mortal Strike"]), ("a creature below 35%", s["low"]), ("Heroic Strike up", s["mow"]),
                           ("Rage at 130", x["rage"] >= 1300)):
                state[ref][key] += bool(v)
        if name in last:
            last[name] = t
        if name == "Cleave":
            combo -= combo > 0
        if name == "Colossus Smash":
            combo = 2
        if name == "Overpower":
            charges = max(0, charges - 1)
cols = ["Cleave", "Execute", "Overpower", "Mortal Strike", "Execute paid", "Heroic Strike", "Slam", "nothing"]
print(f"targets {MIN}-{MAX}, rows {WHICH}\n{'reference cast':16s}{'n':>6s} ours: " + "".join(f"{c:>15s}" for c in cols) + "   (% of the row)")
same = tot = 0
for r in cols[:-1]:
    n = sum(v for (a, _), v in pairs.items() if a == r)
    if n:
        print(f"{r:16s}{n:6d}       " + "".join(f"{100 * pairs[r, c] / n:15.0f}" for c in cols))
        same += pairs[r, r]; tot += n
print(f"equal choices {same} of {tot} ({100 * same / tot:.0f}%)")
ours = Counter()
for (a, b), v in pairs.items():
    ours[b] += v
print("choices in these states, reference / ours: " + ", ".join(f"{c} {sum(v for (a, _), v in pairs.items() if a == c)}/{ours[c]}" for c in cols))
keys = ["Sudden Death up", "Cleave ready", "Overpower ready", "Mortal Strike ready", "a creature below 35%", "Heroic Strike up", "Rage at 130"]
print(f"{'state at the cast':16s}{'n':>6s}  %: " + "".join(f"{c:>22s}" for c in keys))
for r in cols[:-1]:
    if state[r]["n"]:
        print(f"{r:16s}{state[r]['n']:6d}     " + "".join(f"{100 * state[r][c] / state[r]['n']:22.0f}" for c in keys))
print()
