#!/usr/bin/env python3
"""Per-spell cast rate, healing per cast and overheal of the raid healers of one encounter against the reference player.

usage: healer_rates.py <bots-events.sqlite> <encounter id> <suffix>

Ours: encounter_spell rows (kind cast = casts; heal + absorb amount and overheal per spell id), per minute of the
encounter. Reference: docs/reference/wcl/3470-raid-finder-nekzali.json cast_counts and healing per player, per minute
of its 192 s kill. The reference stores no per-spell overheal.
"""
import json
import sqlite3
import sys
from pathlib import Path

REF = Path(__file__).resolve().parents[3] / "docs/reference/wcl/3470-raid-finder-nekzali.json"
if not REF.exists():
    REF = Path("/home/accoleon/wowmidnight/docs/reference/wcl/3470-raid-finder-nekzali.json")

PLAYERS = {  # bot stem -> reference label, spells
    "Baehelk": ("Druid-Restoration 1", [8936, 774, 48438, 18562, 33763]),
    "Kraenell": ("Druid-Restoration 2", [8936, 774, 48438, 18562, 33763]),
    "Raereil": ("Monk-Mistweaver 1", [124682, 116670, 107428, 116680, 115151, 100784, 100780]),
    "Dunoubrel": ("Priest-Discipline 1", [194509, 472433, 17, 1253593, 2061, 47540, 585, 8092, 32379]),
}
# Spell ids whose cast is logged under another id (Rising Sun Kick casts as Rushing Wind Kick with the talent;
# the Discipline Flash Heal button casts Shadow Mend).
ALIASES = {107428: [107428, 467307], 2061: [2061, 186263]}
# Spell ids whose healing is logged under another id (Renewing Mist's periodic aura, the ally Penance bolt).
HEAL_IDS = {115151: [119611], 47540: [47750]}
# Thunder Focus Tea has no heal row: its casts are the own-aura applications.
AURA_CASTS = {116680}


def main():
    db, enc, suffix = sys.argv[1], int(sys.argv[2]), sys.argv[3]
    ref = json.load(open(REF))
    ref_min = ref["duration_s"] / 60
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    opened, ended, result = con.execute("SELECT opened_ms, ended_ms, result FROM encounter WHERE id=?", (enc,)).fetchone()
    our_min = (ended - opened) / 60000
    print(f"encounter {enc}: {result}, {(ended - opened) / 1000:.1f} s; reference {ref['duration_s']:.1f} s")
    for stem, (label, spells) in PLAYERS.items():
        name = stem + suffix
        row = con.execute("SELECT guid FROM encounter_player WHERE encounter=? AND name LIKE ?", (enc, name + "%")).fetchone()
        if not row:
            print(f"{name}: not in encounter")
            continue
        guid = row[0]
        rp = next(p for p in ref["players"] if p["name"] == label)
        print(f"\n{name} against {label}")
        print(f"{'spell':>8} {'name':24} {'casts':>5} {'/min':>6} {'ref':>4} {'ref/min':>7} {'ratio':>5} "
              f"{'heal/cast':>9} {'ref/cast':>9} {'overheal%':>9}")
        for sid in spells:
            ids = ALIASES.get(sid, [sid])
            q = ",".join(str(i) for i in ids)
            if sid in AURA_CASTS:
                casts = con.execute(f"SELECT COALESCE(SUM(applications),0) FROM encounter_aura "
                                    f"WHERE encounter=? AND guid=? AND spell IN ({q}) AND source_guid=guid",
                                    (enc, guid)).fetchone()[0]
            else:
                casts = con.execute(f"SELECT COALESCE(SUM(hits),0) FROM encounter_spell WHERE encounter=? AND guid=? "
                                    f"AND spell IN ({q}) AND kind='cast'", (enc, guid)).fetchone()[0]
            q = ",".join(str(i) for i in ids + HEAL_IDS.get(sid, []))
            amount, over = con.execute(f"SELECT COALESCE(SUM(amount),0), COALESCE(SUM(overheal),0) FROM encounter_spell "
                                       f"WHERE encounter=? AND guid=? AND spell IN ({q}) AND kind IN ('heal','absorb')",
                                       (enc, guid)).fetchone()
            rc = sum(rp["cast_counts"].get(str(i), {}).get("n", 0) for i in ids)
            rh = sum(rp["abilities"]["healing"].get(str(i), {}).get("amount", 0) for i in ids + HEAL_IDS.get(sid, []))
            nm = next((rp["cast_counts"][str(i)]["name"] for i in ids if str(i) in rp["cast_counts"]), "")
            nm = nm or str(sid)
            rate, rrate = casts / our_min, rc / ref_min
            ratio = f"{rate / rrate:5.2f}" if rrate else "    -"
            hpc = f"{amount / casts:9.0f}" if casts and amount else "        -"
            rpc = f"{rh / rc:9.0f}" if rc and rh else "        -"
            oh = f"{100 * over / (amount + over):9.1f}" if amount + over else "        -"
            print(f"{sid:>8} {nm[:24]:24} {casts:5d} {rate:6.2f} {rc:4d} {rrate:7.2f} {ratio} {hpc} {rpc} {oh}")


if __name__ == "__main__":
    main()
