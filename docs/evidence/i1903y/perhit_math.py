#!/usr/bin/env python3
"""Offline per-hit math for item 1903 i1903y: the i1903q per-hit ratios (ours `post` vs the reference's unmitigated hit,
prehit-before.txt on slice/i1903q) with the multipliers this slice's talent scripts add, read against the reference
Arms Warrior's own damage events (buffs at each hit).

usage: perhit_math.py <i1903q-ref-hoard.json> (the decompressed raw window named in docs/evidence/i1903q/RAW-WINDOWS.md)
"""
import json
import statistics
import sys

ARMS_SOURCE = 4          # the Arms Warrior's actor id in Rq8vjW6TXLaMwYPA#1
BOSS = 28                # The Hoardmonger's actor id in that window

# i1903q prehit-before.txt (Warrior-Arms): ref unmitigated median, ours post median, our attack power at cast.
BEFORE = {
    "Mortal Strike": (12294, 73736, 58536, 4249),
    "Overpower": (7384, 79694, 53482, 4193),
    "Heroic Strike": (1269383, 110494, 66578, 4193),
    "Bladestorm": (50622, 30562, 25816, 4249),
    "Execute": (260798, 70568, 62412, 4234),
    "Deep Wounds (tick)": (262115, 8571, 1810, 4193),
}
REF_AP = 4657            # the reference's attack power at cast (i1903q ref-ap-at-cast.txt)


def main(path):
    data = json.load(open(path))
    events = data["events"] if isinstance(data, dict) else data
    arms = [e for e in events if e.get("sourceID") == ARMS_SOURCE and e.get("type") == "damage"]

    def hits(spell, boss_only=True):
        return [e for e in arms if e.get("abilityGameID") == spell and (not boss_only or e.get("targetID") == BOSS)]

    # Battlefield Commander 424742: Battle Shout's 5% attack power +3% on the warrior itself.
    commander = 1.08 / 1.05
    # Opportunist 456120 (+20% per stack on Overpower): the share of the reference's Overpower hits that carried it.
    op = hits(7384, boss_only=False)
    op_opp = sum(1 for e in op if ".456120." in "." + e.get("buffs", ""))
    opportunist = 1 + 0.20 * (op_opp / len(op) if op else 0)
    # Culling Cyclone 444778: +20% split over the strike's targets; per Bladestorm tick timestamp, the targets hit.
    bs = hits(50622, boss_only=False)
    per_tick = {}
    for e in bs:
        per_tick.setdefault(e["timestamp"] // 100, set()).add(e.get("targetID"))
    targets = statistics.median([len(v) for v in per_tick.values()]) if per_tick else 1
    cyclone = 1 + 0.20 / max(1, targets)

    extra = {"Overpower": opportunist, "Bladestorm": cyclone}
    print(f"multipliers: Battlefield Commander x{commander:.3f} (all), Opportunist x{opportunist:.3f} on Overpower "
          f"({op_opp}/{len(op)} reference Overpower hits carried 456120), Culling Cyclone x{cyclone:.3f} on Bladestorm "
          f"(median {targets} targets per strike)")
    print(f"{'ability':22} {'ref unmit':>10} {'ours post':>10} {'before':>7} {'AP-norm':>8} {'now':>7}")
    for name, (spell, ref, ours, ap) in BEFORE.items():
        before = ours / ref
        ap_norm = before * REF_AP / ap
        now = ap_norm * commander * extra.get(name, 1.0)
        print(f"{name:22} {ref:>10,} {ours:>10,} {before:>7.2f} {ap_norm:>8.2f} {now:>7.2f}")

    # Deep Wounds rolls (SPELL_ATTR10_ROLLING_PERIODIC): the reference's boss ticks start at the base tick and grow with
    # every reapplication; i1903q's ours were trash ticks, where the bleed rarely rolls.
    dw = hits(262115)
    amounts = sorted(e.get("amount", 0) for e in dw if e.get("hitType") == 1)
    if amounts:
        print(f"reference Deep Wounds on the boss, normal ticks: n {len(amounts)} min {amounts[0]:,} "
              f"median {statistics.median(amounts):,.0f} max {amounts[-1]:,}")


if __name__ == "__main__":
    main(sys.argv[1])
