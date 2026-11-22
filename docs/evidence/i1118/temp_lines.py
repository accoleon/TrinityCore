#!/usr/bin/env python3
"""Item 1118: read the DEBUGTEMP1118 lines of a slice Server.log between two line numbers (pull.sh prints them).

Per Holy Paladin: every 387812 energize and the cast it follows (the last non-triggered cast before it, and whether an
Infusion of Light 54149 consumption by that cast came first), every 356717 energize, every 54149 consumption by spell,
Holy Light casts with Infusion of Light up, Holy Power from 54149, 1270617 grants per Shield of the Righteous 415091,
the Holy Shock recharge before/after each Shield, Avenging Wrath 31884 casts and the lowest mana seen.

usage: temp_lines.py <Server.log> <from line> <to line> [label]
"""
import collections
import re
import sys

CAST = re.compile(r"DEBUGTEMP1118 cast: (\S+) spell (\d+) triggered (\d) iol_charges (-?\d+) mana (\d+) max_mana (\d+)")
ENERGIZE = re.compile(r"DEBUGTEMP1118 energize: (\S+) spell (\d+) amount (-?\d+) power (\d+) mana (\d+) max_mana (\d+) holy_power (\d+)")
CONSUME = re.compile(r"DEBUGTEMP1118 iol_consume: (\S+) by spell (\d+) charges_left (\d+) max_charges (\d+)")
CONSECRATION = {81297, 26573, 204242}
SOTR = re.compile(r"DEBUGTEMP1118 sotr_holy_shock: (\S+) reduction (\d+) ms recharge (\d+) -> (\d+) ms charges (\d+) -> (\d+) \(max (\d+)\) cooldown (\d+) -> (\d+) ms")


def main():
    path, lo, hi = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    label = sys.argv[4] if len(sys.argv) > 4 else f"lines {lo}-{hi}"
    st = collections.defaultdict(lambda: {
        "last_cast": None, "last_consume": None, "dr": [], "dr_bad": [], "e356717": 0, "consume": collections.Counter(),
        "hl_with_iol": 0, "hl": 0, "hp54149": 0, "sotr": 0, "mana1270617": 0, "sotr_lines": [], "aw": 0, "min_mana": None,
        "jud": 0, "jud_iol": 0, "fol_iol": 0, "fol": 0, "max_charges": set()})
    with open(path, errors="replace") as f:
        for n, line in enumerate(f, 1):
            if n < lo or n > hi or "DEBUGTEMP1118" not in line or "Qholy" not in line:
                continue
            if m := CAST.search(line):
                who, spell, trig, charges, mana, maxm = m.group(1), int(m.group(2)), m.group(3) == "1", int(m.group(4)), int(m.group(5)), int(m.group(6))
                s = st[who]
                s["min_mana"] = mana if s["min_mana"] is None else min(s["min_mana"], mana)
                # Consecration's damage 81297 (and the Consecration aura 26573 / 204242) is logged untriggered from inside
                # Judgment's own cast (Righteous Judgment 414113 builds it): it does not end the Judgment's sequence.
                if not trig and spell not in CONSECRATION:
                    s["last_cast"] = (spell, charges)
                    s["last_consume"] = None
                    if spell == 82326:
                        s["hl"] += 1
                        s["hl_with_iol"] += charges > 0
                    if spell == 275773:
                        s["jud"] += 1
                        s["jud_iol"] += charges > 0
                    if spell == 19750:
                        s["fol"] += 1
                        s["fol_iol"] += charges > 0
                    if spell == 415091:
                        s["sotr"] += 1
                    if spell == 31884:
                        s["aw"] += 1
            elif m := CONSUME.search(line):
                who, spell = m.group(1), int(m.group(2))
                st[who]["consume"][spell] += 1
                st[who]["last_consume"] = spell
                st[who]["max_charges"].add(int(m.group(4)))
            elif m := ENERGIZE.search(line):
                who, spell, amount, power, maxm = m.group(1), int(m.group(2)), int(m.group(3)), int(m.group(4)), int(m.group(6))
                s = st[who]
                if spell == 387812:
                    ok = s["last_cast"] and s["last_cast"][0] in (275773, 1241413) and s["last_consume"] in (275773, 1241413) and amount * 200 == maxm
                    (s["dr"] if ok else s["dr_bad"]).append((s["last_cast"], s["last_consume"], amount, maxm))
                elif spell == 356717:
                    s["e356717"] += 1
                elif spell == 54149 and power == 9:
                    s["hp54149"] += amount
                elif spell == 1270617:
                    s["mana1270617"] += 1
            elif m := SOTR.search(line):
                st[m.group(1)]["sotr_lines"].append(tuple(int(x) for x in m.groups()[1:]))
    print(f"### {label}")
    for who in sorted(st):
        s = st[who]
        print(f"{who}: 387812 grants {len(s['dr'])} after a consuming Judgment/Hammer of Wrath at 0.5% max mana "
              f"(amounts {sorted(set(a for _, _, a, _ in s['dr']))}), other 387812 {len(s['dr_bad'])} {s['dr_bad'][:3]}; "
              f"356717 {s['e356717']}; 54149 consumed by {dict(s['consume'])} (max charges {sorted(s['max_charges'])}); "
              f"Holy Light casts {s['hl']} ({s['hl_with_iol']} with 54149 up); Judgment casts {s['jud']} ({s['jud_iol']} with 54149 up), "
              f"Holy Power from 54149 {s['hp54149']}; Flash of Light {s['fol']} ({s['fol_iol']} with 54149 up); "
              f"Shield of the Righteous {s['sotr']} casts, 1270617 grants {s['mana1270617']}, Holy Shock lines {len(s['sotr_lines'])}; "
              f"Avenging Wrath {s['aw']}; lowest mana {s['min_mana']}")
        moved = [l for l in s["sotr_lines"] if l[1] > 0]
        for l in moved:
            red, rb, ra, cb, ca, mx, cdb, cda = l
            verdict = "2.0 s shorter" if (cb == ca and rb - ra == red) else ("charge back, next recharge 2.0 s on" if ca == cb + 1 else "?")
            print(f"    sotr: recharge {rb} -> {ra} ms, charges {cb} -> {ca} (max {mx}): {verdict}")
        idle = len(s["sotr_lines"]) - len(moved)
        if idle:
            print(f"    sotr: {idle} Shield(s) with Holy Shock fully charged (nothing to move)")


main()
