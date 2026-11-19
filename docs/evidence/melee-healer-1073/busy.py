#!/usr/bin/env python3
"""Healer busy share per combat window (item 1032; item 1073 adds the Mistweaver and the Holy Paladin 90 spells).

Reads a slice's bots-events.sqlite (read-only) for one bot:
  windows  Combat.rotation.engage -> Combat.rotation.fight_end, merged when closer than 1.5 s,
           cut at the bot's Combat.death.died (dead time is not idle time).
  busy     the union of [t, t + max(GCD, cast time or channel length)] over the bot's
           Combat.rotation.cast what=cast rows; a cast with a later Combat.rotation.cast_cancelled
           row of the same spell counts only its elapsed part (a cancelled cast refunds the GCD).
  idle     every gap of the union longer than the GCD, attributed to the Combat.rotation.idle
           reasons inside it (time-weighted: each idle event holds until the next one).

Spell timing (DB2, dev-tools/wowdb2): SpellCooldowns.StartRecoveryTime = 1500 for every row below;
SpellMisc.CastingTimeIndex -> SpellCastTimes.Base: 585/2061/8092 index 16/16/295 = 1500 ms,
194509 index 5 = 2000 ms, the rest index 1 = 0; Penance 47540 triggers the channel 47758 (damage) /
47757 (heal), DurationIndex 39 = 2000 ms. Haste is ignored (the listed times are upper bounds).

usage: busy.py <bots-events.sqlite> <bot> [--run N] [--since MS] [--until MS]
"""
import argparse
import collections
import json
import sqlite3
import sys

GCD_MS = 1500
CAST_MS = {585: 1500, 2061: 1500, 8092: 1500, 194509: 2000, 47540: 2000, 19750: 1500, 82326: 2000, 116670: 1500, 124682: 2000}
# Discipline Priest 256, then Holy Paladin 65 (633 Lay on Hands, 19750 Flash of Light, 82326 Holy Light,
# 85673 Word of Glory, 53563 Beacon of Light, 275773 Judgment, 26573 Consecration, 35395 Crusader Strike).
# 47540 Penance and 20473 Holy Shock are a heal on a party member and damage on an enemy (TARGETED).
HEAL = {17, 139, 2061, 194509, 33206, 19236, 47540, 633, 19750, 82326, 85673, 53563, 20473,
        85222, 156322, 375576, 114165,                          # Light of Dawn, Eternal Flame, Divine Toll, Holy Prism
        116670, 124682, 115151, 399491, 205406, 116849}         # Vivify, Enveloping Mist, Renewing Mist, Sheilun's Gift, Life Cocoon
DAMAGE = {589, 8092, 585, 32379, 132157, 15487, 47540, 275773, 26573, 35395, 20473,
          53600, 415091, 24275, 375576, 114165,                # Shield of the Righteous, Hammer of Wrath
          107428, 100784, 100780, 101546, 117952}              # Rising Sun Kick, Blackout Kick, Tiger Palm, Spinning Crane Kick, Crackling Jade Lightning
TARGETED = {47540, 20473, 375576, 114165}
MERGE_MS = 1500


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("bot")
    ap.add_argument("--run", type=int)
    ap.add_argument("--since", type=int, default=0)
    ap.add_argument("--until", type=int, default=1 << 62)
    a = ap.parse_args()

    db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    row = db.execute("SELECT guid FROM bot WHERE name = ? COLLATE NOCASE", (a.bot,)).fetchone()
    if not row:
        sys.exit(f"no bot {a.bot}")
    guid = row[0]
    players = {r[0] for r in db.execute("SELECT name FROM bot")}
    q = ("SELECT t, subsystem, feature, type, payload, run_id FROM event WHERE guid = ? AND t >= ? AND t <= ?"
         + (" AND run_id = ?" if a.run else "") + " ORDER BY t, id")
    args = [guid, a.since, a.until] + ([a.run] if a.run else [])
    ev = [(t, f"{s}.{f}.{ty}", json.loads(p)) for t, s, f, ty, p, _ in db.execute(q, args)]

    # Windows.
    raw = []
    start = None
    for t, kind, p in ev:
        if kind == "Combat.rotation.engage" and start is None:
            start = t
        elif kind == "Combat.rotation.fight_end" and start is not None:
            raw.append([start, t, p.get("result", "")])
            start = None
    merged = []
    for w in raw:
        if merged and w[0] - merged[-1][1] < MERGE_MS:
            merged[-1][1] = w[1]
            merged[-1][2] = w[2]
        else:
            merged.append(list(w))
    deaths = [t for t, kind, _ in ev if kind == "Combat.death.died"]
    windows = []
    for s, e, res in merged:
        d = next((t for t in deaths if s <= t <= e + MERGE_MS), None)
        windows.append((s, min(e, d) if d else e, res, d is not None))

    # Casts and their busy span.
    casts = [(t, p) for t, kind, p in ev if kind == "Combat.rotation.cast" and p.get("what") == "cast"]
    cancels = [(t, p) for t, kind, p in ev if kind == "Combat.rotation.cast_cancelled"]
    spans = []
    for i, (t, p) in enumerate(casts):
        spell = int(p["spell"])
        length = max(GCD_MS, CAST_MS.get(spell, 0))
        nxt = casts[i + 1][0] if i + 1 < len(casts) else 1 << 62
        c = next((cp for ct, cp in cancels if t <= ct < nxt and int(cp.get("spell", 0)) == spell), None)
        if c and int(c.get("cast_ms", 0)) > 0:
            length = max(0, int(c["cast_ms"]) - int(c.get("left_ms", 0)))
        heal = spell in HEAL and (spell not in TARGETED or p.get("target") in players)
        spans.append((t, t + length, spell, "heal" if heal else ("damage" if spell in DAMAGE else "other"), p.get("target")))

    idle = [(t, p) for t, kind, p in ev if kind == "Combat.rotation.idle"]
    refused = [(t, p) for t, kind, p in ev if kind == "Combat.rotation.cast_refused"]

    def reason_of(p):
        why = p.get("why", "?")
        if why.startswith("no_rule_matched"):
            why += " (moving)" if p.get("moving") else ""
        return why

    tot = collections.Counter()
    idle_tot = collections.Counter()
    idle_n = collections.Counter()
    print(f"bot {a.bot} (guid {guid}) run {a.run or 'all'}")
    print(f"{'window':>8} {'start':>14} {'alive_s':>8} {'busy_s':>7} {'share':>6} {'heal':>5} {'dmg':>4} {'oth':>4} {'died':>5} result")
    for n, (s, e, res, died) in enumerate(windows, 1):
        span = e - s
        if span <= 0:
            continue
        iv = sorted((max(s, b), min(e, f)) for b, f, *_ in spans if b < e and f > s)
        busy = 0
        cur = None
        gaps = []
        last = s
        for b, f in iv:
            if b > last:
                gaps.append((last, b))
            if cur is None or b > cur[1]:
                if cur:
                    busy += cur[1] - cur[0]
                cur = [b, f]
            else:
                cur[1] = max(cur[1], f)
            last = max(last, f)
        if cur:
            busy += cur[1] - cur[0]
        if last < e:
            gaps.append((last, e))
        cls = collections.Counter(c for b, f, sp, c, tg in spans if s <= b < e)
        tot.update({"alive_ms": span, "busy_ms": busy, "heal": cls["heal"], "damage": cls["damage"], "other": cls["other"],
                    "windows": 1, "died": int(died)})
        print(f"{n:>8} {s:>14} {span/1000:>8.1f} {busy/1000:>7.1f} {busy/span:>6.0%} {cls['heal']:>5} {cls['damage']:>4} {cls['other']:>4} {str(died):>5} {res}")
        for g0, g1 in gaps:
            if g1 - g0 <= GCD_MS:
                continue
            # Time-weighted reasons: an idle event holds until the next idle event or the gap's end.
            inside = [(t, p) for t, p in idle if g0 - 1000 <= t < g1]
            weights = collections.Counter()
            for k, (t, p) in enumerate(inside):
                t0 = max(t, g0)
                t1 = min(inside[k + 1][0] if k + 1 < len(inside) else g1, g1)
                if t1 > t0:
                    weights[reason_of(p)] += t1 - t0
            covered = sum(weights.values())
            if g1 - g0 - covered > 0:
                weights["no idle event (rotation not ticking)"] += g1 - g0 - covered
            top = ", ".join(f"{r} {w/1000:.1f}s" for r, w in weights.most_common())
            refs = sorted({f"{p.get('spell')}:{p.get('result')}" for t, p in refused if g0 <= t < g1})
            print(f"           gap {g0 - s:>7} ms +{(g1 - g0)/1000:.1f}s: {top}" + (f" | refused {' '.join(refs)}" if refs else ""))
            for r, w in weights.items():
                idle_tot[r] += w
                idle_n[r] += 1
    if not tot["alive_ms"]:
        print("no windows")
        return
    print(f"\nTOTAL windows {tot['windows']} alive {tot['alive_ms']/1000:.1f}s busy {tot['busy_ms']/1000:.1f}s "
          f"share {tot['busy_ms']/tot['alive_ms']:.1%}; casts heal {tot['heal']} damage {tot['damage']} other {tot['other']}; died in {tot['died']}")
    print("idle attribution (gaps > GCD):")
    for r, w in idle_tot.most_common():
        print(f"  {w/1000:>7.1f}s {idle_n[r]:>4} gap(s)  {r}")
    nopow = sum(1 for t, p in refused if p.get("result") == "SPELL_FAILED_NO_POWER"
                and any(s <= t <= e for s, e, *_ in windows))
    nopow_idle = sum(1 for t, p in idle if p.get("why") == "SPELL_FAILED_NO_POWER")
    print(f"SPELL_FAILED_NO_POWER: {nopow} cast_refused row(s), {nopow_idle} idle event(s)")


if __name__ == "__main__":
    main()
