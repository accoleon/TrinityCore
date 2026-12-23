#!/usr/bin/env python3
"""Generate the world migration that ports LoreWalker's spawns of quest-objective creatures.

A quest objective is supplied by a creature when a MONSTER objective (quest_objectives Type 0) names its entry or its
KillCredit1/2, or when its loot has the item of an ITEM objective (Type 1). For every such creature that we spawn
nowhere while LoreWalker spawns it on the map, this ports:
  - the spawns (our guids from --guid-base) in phase 0: a spawn within DUP_YD of a kept one of the same entry is
    dropped. A creature with the FLOATING static flag keeps its height; any other is put on the navmesh, or dropped
    where there is none (nav_height.py). A standing creature with PACK or more spawns wanders WANDER yd, because
    LoreWalker puts several entries on one spot;
  - creature_template.faction when ours is 35 (friendly) and LoreWalker's is not, with a BaseAttackTime when ours is 0;
  - the DifficultyID 0 level scaling (ContentTuningID, expansion and modifiers) when ours has ContentTuningID 0;
  - the FLOATING static flag, which keeps a flying creature in the air.
Everything else of the template stays ours. A creature we already spawn is listed in the report and left alone.

Usage:
  gen_lw_quest_creatures.py --stack i2045 --map 0 --box X0,X1,Y0,Y1 --lw-dir DIR --guid-base N --guid-last N
      --out WORLD.sql [--report FILE.tsv]
--lw-dir holds `mysql -B` exports: lw_creature.tsv, lw_creature_template.tsv, lw_creature_template_difficulty.tsv.
"""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from gen_lw_objective_gameobjects import insert, ours, parse_file  # noqa: E402
from nav_height import NavHeight  # noqa: E402

FRIENDLY = "35"
FLOATING = 0x20000000
DUP_YD = 3.0
PACK = 5
WANDER = 8
ATTACK_TIME = 2000
SCALING = ["ContentTuningID", "HealthScalingExpansion", "HealthModifier", "ManaModifier", "ArmorModifier", "DamageModifier"]


def dups(spawns):
    kept = []
    for s in spawns:
        p = [float(s["position_" + k]) for k in "xyz"]
        if all(sum((a - b) ** 2 for a, b in zip(p, q)) > DUP_YD ** 2 for _, q in kept):
            kept.append((s, p))
    return [s for s, _ in kept]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--map", type=int, required=True)
    ap.add_argument("--box", required=True, help="xmin,xmax,ymin,ymax: only LoreWalker spawns inside are ported")
    ap.add_argument("--lw-dir", required=True)
    ap.add_argument("--guid-base", type=int, required=True)
    ap.add_argument("--guid-last", type=int, required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report")
    a = ap.parse_args()
    box = [float(v) for v in a.box.split(",")]
    d = Path(a.lw_dir)
    nav = NavHeight(a.map)

    lw_sp = {}
    for r in sorted(parse_file(d / "lw_creature.tsv"), key=lambda r: int(r["guid"])):
        if (r["map"] == str(a.map) and box[0] <= float(r["position_x"]) <= box[1]
                and box[2] <= float(r["position_y"]) <= box[3]):
            lw_sp.setdefault(r["id"], []).append(r)
    if not lw_sp:
        sys.exit("no LoreWalker spawn in the box")
    ids = ",".join(sorted(lw_sp, key=int))
    lw_tpl = {r["entry"]: r for r in parse_file(d / "lw_creature_template.tsv")}
    lw_diff = {r["Entry"]: r for r in parse_file(d / "lw_creature_template_difficulty.tsv") if r["DifficultyID"] == "0"}

    tpl = {r["entry"]: r for r in ours(a.stack, "SELECT entry, name, faction, BaseAttackTime, KillCredit1, KillCredit2 "
                                                f"FROM creature_template WHERE entry IN ({ids})")}
    diff = {r["Entry"]: r for r in ours(a.stack, "SELECT Entry, ContentTuningID, StaticFlags1 FROM creature_template_difficulty "
                                                 f"WHERE DifficultyID = 0 AND Entry IN ({ids})")}
    own = f"guid BETWEEN {a.guid_base} AND {a.guid_last}"
    spawned = {r["id"] for r in ours(a.stack, f"SELECT DISTINCT id FROM creature WHERE id IN ({ids}) AND NOT ({own})")}
    credit = sorted({i for t in tpl.values() for i in (t["entry"], t["KillCredit1"], t["KillCredit2"]) if i != "0"}, key=int)
    quests = {}
    for r in ours(a.stack, "SELECT ObjectID, QuestID FROM quest_objectives WHERE Type = 0 "
                           f"AND ObjectID IN ({','.join(credit) or '0'}) ORDER BY QuestID"):
        for t in tpl.values():
            if r["ObjectID"] in (t["entry"], t["KillCredit1"], t["KillCredit2"]):
                quests.setdefault(t["entry"], []).append(r["QuestID"])
    for r in ours(a.stack, "SELECT DISTINCT d.Entry, q.QuestID FROM creature_template_difficulty d "
                           "JOIN creature_loot_template l ON l.Entry = d.LootID AND l.ItemType = 0 "
                           "JOIN quest_objectives q ON q.Type = 1 AND q.ObjectID = l.Item "
                           f"WHERE d.DifficultyID = 0 AND d.LootID <> 0 AND l.QuestRequired = 1 AND d.Entry IN ({ids})"):
        quests.setdefault(r["Entry"], []).append(r["QuestID"])

    report, rows, tpl_sql, diff_sql = [], [], [], []
    guid = a.guid_base
    for entry in sorted(lw_sp, key=int):
        name = tpl[entry]["name"] if entry in tpl else ""
        tag = f"{entry}\t{name}"
        if entry not in tpl or entry not in lw_tpl:
            report.append(f"skip\t{tag}\tno creature_template row")
            continue
        if entry not in quests:
            report.append(f"skip\t{tag}\tsupplies no quest objective")
            continue
        if entry in spawned:
            report.append(f"skip\t{tag}\twe already spawn the entry")
            continue
        ld = lw_diff.get(entry)
        flying = ld is not None and int(ld["StaticFlags1"]) & FLOATING != 0
        kept = dups(lw_sp[entry])
        notes = [f"{len(lw_sp[entry]) - len(kept)} duplicate spawns dropped"] if len(kept) < len(lw_sp[entry]) else []
        ported = 0
        for s in kept:
            z = s["position_z"]
            if not flying:
                z, why = nav.ground(s["position_x"], s["position_y"], z)
                if why:
                    notes.append(why)
                if z is None:
                    continue
            wander, move = s["wander_distance"], s["MovementType"]
            if move == "0" and not flying and len(kept) >= PACK:
                wander, move = str(WANDER), "1"
            if move == "1" and float(wander) == 0:
                move = "0"
            if guid > a.guid_last:
                sys.exit("guid range overflow")
            rows.append(dict(guid=str(guid), id=entry, map=str(a.map), spawnDifficulties=s["spawnDifficulties"].strip(),
                             PhaseId="0", PhaseGroup="0", terrainSwapMap="-1", modelid="0", equipment_id=s["equipment_id"],
                             position_x=s["position_x"], position_y=s["position_y"], position_z=z,
                             orientation=s["orientation"], spawntimesecs=s["spawntimesecs"], wander_distance=wander,
                             currentwaypoint="0", MovementType=move, VerifiedBuild="0"))
            guid += 1
            ported += 1
        if tpl[entry]["faction"] == FRIENDLY and lw_tpl[entry]["faction"] != FRIENDLY:
            swing = f", `BaseAttackTime` = {ATTACK_TIME}" if tpl[entry]["BaseAttackTime"] == "0" else ""
            tpl_sql.append(f"UPDATE `creature_template` SET `faction` = {lw_tpl[entry]['faction']}{swing} WHERE `entry` = {entry};")
            notes.append(f"faction {lw_tpl[entry]['faction']}")
        if ld and entry in diff:
            sets = [f"`{c}` = {ld[c]}" for c in SCALING] if diff[entry]["ContentTuningID"] == "0" else []
            if flying:
                sets.append(f"`StaticFlags1` = `StaticFlags1` | {FLOATING:#x}")
                notes.append("floating")
            if sets:
                diff_sql.append(f"UPDATE `creature_template_difficulty` SET {', '.join(sets)} WHERE `Entry` = {entry} AND `DifficultyID` = 0;")
        report.append(f"add\t{tag}\tquests {','.join(sorted(set(quests[entry]), key=int))}: {ported} spawns"
                      + (" (" + "; ".join(notes) + ")" if notes else ""))

    out = ["-- Quest objective creatures ported from LoreWalker: spawns, hostility and level scaling.",
           "-- Generated by contrib/bots/gen_lw_quest_creatures.py.", "",
           f"DELETE FROM `creature` WHERE `guid` BETWEEN {a.guid_base} AND {a.guid_last};"]
    if rows:
        out.append(insert("creature", rows, list(rows[0])))
    out += ["", "-- Factions"] + tpl_sql + ["", "-- Level scaling, combat modifiers and flight"] + diff_sql
    Path(a.out).write_text("\n".join(out) + "\n")
    if a.report:
        Path(a.report).write_text("\n".join(report) + "\n")
    print(f"ported {sum(r.startswith('add') for r in report)} creatures, {len(rows)} spawns", file=sys.stderr)


if __name__ == "__main__":
    main()
