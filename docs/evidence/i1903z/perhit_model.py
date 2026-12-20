"""Offline per-hit check: the reference Brewmaster's unmitigated normal hits (Rq8vjW6TXLaMwYPA#1, The Hoardmonger window,
ref-hoard.json) against this build's per-hit formula hit = coefficient x AP x pctDone x spell modifiers x target factor.
For each ability it prints the reference hit, the modifier product this build applies for the same buffs (the DmgDone
`spellmodMul` of i1903v's before log, times the factors this branch adds), and the implied AP x pctDone the reference hit
needs. Equal implied values across abilities mean the per-ability multipliers match; the gap to our bot's AP x pctDone
(the before log) is the stat gap, not a spell multiplier.
usage: perhit_model.py REF_HOARD_JSON"""
import json, statistics as st, sys
from collections import defaultdict
d = json.load(open(sys.argv[1]))
ev = [e for e in d["events"] if e.get("type") == "damage" and e.get("sourceID") == 1 and e["hitType"] == 1 and not e.get("tick")]
casts = defaultdict(list)
for e in ev:
    casts[(e["abilityGameID"], e["timestamp"] // 100)].append(e)
def single(sid):  # hits of casts that struck one target
    return [es[0]["unmitigatedAmount"] for (s, _), es in casts.items() if s == sid and len(es) == 1]
def buffed(sid, need):
    return [e["unmitigatedAmount"] for e in ev if e["abilityGameID"] == sid and need <= {int(x) for x in e.get("buffs", "").split(".") if x}]
OURS_AP, OURS_SP, OURS_PCT = 5009, 4809, 1.2623  # Viadoka, i1903v before log (Tiger Palm line)
rows = [
    # ability, ref hits, coefficient (AP unless noted), this build's modifier product, note
    ("Tiger Palm (Blackout Combo + Counterstrike)", buffed(100780, {228563, 383800}), 0.9, 1.03 * 1.73 * 2.0 * 1.2 * 2.5 * 2.0,
     "137023 x1.03 x1.73, Face Palm x2, 1265138 x1.2, Blackout Combo x2.5, Counterstrike x2"),
    ("Keg Smash (single target)", single(121253), 1.9, 1.236 * 1.5 * 1.5,
     "137023 x1.03, 1265138 x1.2, primary x1.5 (EFFECT_7), Stormstout's Last Keg x1.5"),
    ("Blackout Kick", buffed(205523, set()), 1.066, 4.3058, "spellmodMul of the before log"),
    ("Breath of Fire (single target, Balanced Stratagem up)", [h for h in single(115181)], 1.0, 2.06 * 1.03 ** 2,
     "137023 x1.03, Dragonfire Brew x2, Balanced Stratagem 451508 3% x2 stacks (assumed)"),
    ("Harmonic Surge (single target, 1 charge)", single(1271011), 4.0 * OURS_SP / OURS_AP, 0.55 * 1.03 ** 2,
     "SP coefficient 4.0 (SP/AP as ours), Harmonic Surge EFFECT_0 55% per charge, Balanced Stratagem 3% x2 (assumed)"),
]
print(f"{'ability':52s} {'n':>3s} {'ref hit':>9s} {'coef':>6s} {'mods':>7s} {'ref AP x pct':>12s} | {'ours hit':>9s} ratio")
for name, hits, coef, mods, note in rows:
    if not hits:
        print(f"{name:52s} no reference hits"); continue
    ref = st.median(hits)
    implied = ref / (coef * mods)
    ours = OURS_AP * OURS_PCT * coef * mods
    print(f"{name:52s} {len(hits):3d} {ref:9,.0f} {coef:6.3f} {mods:7.3f} {implied:12,.0f} | {ours:9,.0f} {ours/ref:5.2f}")
    print(f"{'':52s} {note}")
print(f"\nours AP x pctDone (before log) {OURS_AP * OURS_PCT:,.0f}")
