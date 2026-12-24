#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""The dealers' targets round each Spirit of Hunger and Starvation Effigy, and the burst's moments: a log beside its party.

focus_order.py MPLUS_COMPARE_DIR LO HI [ARCHIVE] : per logged run (SUFFIX=RUN below) the log's rows, and with ARCHIVE the party's.
Second 0 = the party's first hit on the Spirit. `aims` counts a member's casts that name a creature.
"""
import importlib.machinery
import importlib.util
import sys
from collections import Counter, defaultdict

PAIRS = {"aa": 26019547, "ab": 26582959, "ac": 26968381, "ad": 26976463, "ae": 27177711, "af": 27217303, "ag": 27263458}
SPIRIT, EFFIGY = 245855, 245567
FEAST = 1238725
CACHE = "/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"
BURST = {31884: "Avenging Wrath", 107574: "Avatar", 227847: "Bladestorm", 446035: "Bladestorm", 167105: "Colossus Smash", 262161: "Warbreaker", 121471: "Shadow Blades",
         185313: "Shadow Dance", 280719: "Secret Technique", 51271: "Pillar", 279302: "Frostwyrm", 152279: "Breath", 1249658: "Breath", 13750: "Adrenaline Rush", 51690: "Killing Spree",
         102543: "Incarnation", 106951: "Berserk", 191427: "Metamorphosis", 198013: "Eye Beam", 114050: "Ascendance", 191634: "Stormkeeper",
         49028: "Dancing Rune Weapon", 50334: "Berserk", 102558: "Incarnation", 132578: "Niuzao", 1246167: "Hunt", 370965: "The Hunt"}


def load(folder):
    path = folder.rstrip("/") + "/mplus-compare"
    loader = importlib.machinery.SourceFileLoader("mpc", path)
    spec = importlib.util.spec_from_loader("mpc", loader)
    mod = importlib.util.module_from_spec(spec)
    sys.modules["mpc"] = mod
    sys.path.insert(0, folder)
    loader.exec_module(mod)
    return mod


def starts(times):
    """The first moments of a channel's ticks: a tick more than 3 s after the last one begins the next channel."""
    out, last = [], -99.0
    for t in times:
        if t - last > 3:
            out.append(t)
        last = t
    return out


def show(title, side, role, spells, feasts):
    lives = {}
    for t, m, s, amount, entry, key in side["hits"]:
        e, a, b, by = lives.setdefault(key, [entry, t, t, Counter()])
        lives[key][1], lives[key][2] = min(a, t), max(b, t)
        by[m] += amount
    spirits = sorted((v[1], v[2]) for v in lives.values() if v[0] == SPIRIT)
    short = {m: sp.split("-")[1][:7] for m, sp in side["members"].items()}
    label = lambda e: {SPIRIT: "Spirit", EFFIGY: "Effigy"}.get(e) or side["names"].get(e) or str(e)  # noqa: E731
    print(f"## {title}")
    for lo, hi in spirits:
        print(f"  Spirit {lo:.1f}-{hi:.1f} s of the key, lived {hi - lo:.1f}; Feasts begun at {[round(f - lo, 1) for f in feasts if lo - 1 <= f <= hi + 2]}")
        for m, sp in side["members"].items():
            if role(sp) in ("healer",):
                continue
            row = []
            for a, b in ((-5, 0), (0, 5), (5, 10), (10, 15), (15, 20), (20, 30), (30, 45)):
                c = Counter(label(x[3])[:16] for x in side["casts"] if x[1] == m and x[3] and lo + a <= x[0] < lo + b and x[0] <= hi)
                row.append(" ".join(f"{k}:{n}" for k, n in c.most_common(3)))
            on = [x for x in side["casts"] if x[1] == m and x[3] and lo <= x[0] <= min(lo + 15, hi)]
            alive = [x for x in side["casts"] if x[1] == m and x[3] and lo <= x[0] <= hi]
            pct = lambda xs: f"{100 * sum(x[3] == SPIRIT for x in xs) / len(xs):.0f}% of {len(xs)}" if xs else "-"  # noqa: E731
            print(f"    {short[m]:8s} 0-15 {pct(on):10s} life {pct(alive):10s} | " + " | ".join(row))
        got = defaultdict(list)
        for t, m, s, _ in side["casts"]:
            if lo - 25 <= t <= lo + 30:
                n = spells.name(s)
                if s in BURST or "Potion" in n or "Heart of Ula" in n or n in ("Light's Potential", "Liquid Luster"):
                    got[short[m]].append(f"{n[:18]}@{t - lo:+.1f}")
        for who, rows in got.items():
            print(f"    burst {who}: {', '.join(rows)}")
    for key, (e, a, b, by) in sorted(lives.items(), key=lambda x: x[1][1]):
        if e != EFFIGY:
            continue
        near = [s for s in spirits if s[0] <= a <= s[1] + 15]
        z = near[-1][0] if near else 0
        aim = Counter(short[c[1]] for c in side["casts"] if c[3] == EFFIGY and a - 1 <= c[0] <= b)
        total = sum(by.values()) or 1
        print(f"  Effigy {a:.1f} ({a - z:+.1f}) lived {b - a:.1f} dmg {total / 1e6:.1f}M by " + " ".join(f"{short[m]} {100 * v / total:.0f}%" for m, v in by.most_common()) + f" | aimed {dict(aim)}")


def main():
    MC = load(sys.argv[1])
    lo, hi = float(sys.argv[2]), float(sys.argv[3])
    archive = sys.argv[4] if len(sys.argv) > 4 else None
    cache = MC.WclCache(CACHE)
    ours = {P.suffix: P for P in MC.Ours(archive).parties(None, None)} if archive else {}
    role = MC.wcllib.spec_role
    for suffix, run in PAIRS.items():
        ref = MC.resolve_ref(str(run), cache)
        spells = MC.Spells(ref.master()[1])
        r = MC.align.ref_side(ref, lo, hi)
        feasts = starts(ref.fs(e["timestamp"]) for e in ref.events("DamageTaken", "Friendlies", lo, hi, check=False) if e.get("abilityGameID") == FEAST)
        show(f"{suffix} log {run}", r, role, spells, feasts)
        P = next((p for s, p in ours.items() if s.endswith(suffix) or s == suffix), None)
        if P:
            side = MC.align.our_side(P, lo, hi)
            side["names"] = {}
            f = starts((t - P.start) / 1000 for (t,) in P.db.q("select t from damage_taken where run_id=? and instance_id=? and spell=? order by t", P.run, P.instance, FEAST))
            d = P.db.q("select t, payload from event_row where run_id=? and instance_id=? and type='died' order by t", P.run, P.instance)
            print(f"  deaths ours {suffix}:", [round((t - P.start) / 1000, 1) for t, _ in d])
            show(f"{suffix} ours", side, role, spells, f)


main()
