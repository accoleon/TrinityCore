#!/usr/bin/env python3
"""Generate the world migration that makes Isle of Dorn and Ringing Deeps kill, gossip and use quests completable.

Spawns come from an export of LoreWalker's rows (`lw_creature.tsv`, `lw_creature_template.tsv`,
`lw_creature_template_difficulty.tsv`, tab-separated with a header); a creature LoreWalker does not place where the
Zygor guide sends the player gets hand-listed points (MANUAL). Every z is checked against the navmesh: a reference z
within NAV_KEEP of a surface is kept, one within NAV_SNAP is moved onto it, any other spawn is dropped. An entry we
already spawn on the map (outside this file's guid block) is skipped.

The template changes are limited to what a kill needs: a faction a player can attack where ours is friendly (35) and a
ContentTuningID where ours is 0, both from the reference rows.

Usage:
  gen_lw_khaz_algar_quest_creatures.py --stack i2047 --lw-dir build/i2047 --out WORLD.sql [--report FILE.tsv]
      [--guid-base 99700000 --guid-last 99709999]
"""
import argparse
import collections
import math
import sys
from pathlib import Path

from wowroot import REPO  # noqa: E402
from gen_lw_khaz_algar_quest_gameobjects import insert, lit, ours, tsv  # noqa: E402
from gen_quest_areatrigger_spawns import mesh_heights  # noqa: E402

NAV_KEEP = 1.5
NAV_SNAP = 3.0
DUP_YD = 1.0

# entry -> map. The kill targets and the creature the Titan Emitter summons (222946, no spawn row).
KILL = {"214162": 2601, "217833": 2552, "220246": 2552, "220249": 2552, "220252": 2552, "220308": 2552,
        "225889": 2552, "225900": 2552, "225901": 2552, "225904": 2552, "225905": 2552, "225906": 2552,
        "227388": 2552}
SUMMONED = "222946"
ORB, ORB_CREDIT = "217863", "217867"

# entry -> (map, wander, [(x, y, z hint, source)]) where the reference has no row at the guide point.
MANUAL = {
    # Zygor `goto Isle of Dorn 76.52,18.93` (quest 82682): LoreWalker's Sandsnappers stand on other shores.
    "225889": (2552, 8, [(4063.05 + dx, -4876.77 + dy, 2.0, "Zygor 82682 point") for dx, dy in
                         ((0, 0), (14, 6), (-12, 10), (8, -16), (-16, -9), (24, -6), (-6, 24), (-24, 4))]),
    # Zygor `goto The Ringing Deeps 47.33,35.89` (quest 78900): the walkable floor beside the pipe.
    "214162": (2601, 0, [(2104.8, -3069.7, 424.0, "Zygor 78900 point")]),
    # Zygor `goto Isle of Dorn 77.94,30.27` (quest 79728).
    ORB: (2552, 0, [(3416.91, -4998.12, 2.0, "Zygor 79728 point")]),
}

ATTACKABLE_DEFAULT = "14"
LOOT_225889_ITEM = 232510            # quest 82682 objective 450230; LoreWalker drops the older item 224119
ORB_MENU, ORB_MENU2 = 920470001, 920470002
EMITTER_GO = 99204701
EMITTER_DISPLAY = 76100              # the Titan Orb model of gameobject 382063
EMITTER_POS = (3815.76, -2423.26, 562.5)    # Zygor `goto Isle of Dorn 47.81,23.27` (quest 83087)
PROTOCOL_POS = (3816.2, -2428.63, 563.234, 1.47872)     # LoreWalker's 222946 row
EMITTER_QUEST = 83087
# The Titan Emitter button: kill credit 226842 "Use the Titan Emitter". Also the goober's spell (cast by the object, no
# effect), which tells the bots that using the object credits 226842.
EMITTER_SPELL = 457580

SPAWN_COLS = ["guid", "id", "map", "zoneId", "areaId", "spawnDifficulties", "phaseUseFlags", "PhaseId", "PhaseGroup",
              "terrainSwapMap", "position_x", "position_y", "position_z", "orientation", "spawntimesecs",
              "wander_distance", "MovementType", "VerifiedBuild"]
SMART_COLS = ["entryorguid", "source_type", "id", "link", "Difficulties", "event_type", "event_chance",
              "event_param1", "event_param2", "action_type", "action_param1", "action_param2", "action_param3",
              "action_param4", "action_param5", "action_param6", "target_type", "target_x", "target_y", "target_z",
              "target_o", "comment"]


def smart(entry, source, ident, link, event, ep1, ep2, action, ap, target, comment, pos=(0, 0, 0, 0)):
    ap = list(ap) + [0] * (6 - len(ap))
    values = [entry, source, ident, link, "", event, 100, ep1, ep2, action] + ap + [target] + list(pos) + [comment]
    return dict(zip(SMART_COLS, [str(v) for v in values]))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--lw-dir", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report")
    ap.add_argument("--guid-base", type=int, default=99700000)
    ap.add_argument("--guid-last", type=int, default=99709999)
    ap.add_argument("--mmaps", default=str(REPO / "data/mmaps"))
    a = ap.parse_args()
    d = Path(a.lw_dir)
    entries = sorted(set(KILL) | {ORB}, key=int)
    ids = ", ".join(entries + [SUMMONED])
    base, last = a.guid_base, a.guid_last

    lw_sp = collections.defaultdict(list)
    for r in tsv(d / "lw_creature.tsv"):
        if r["id"] in KILL and int(r["map"]) == KILL[r["id"]]:
            lw_sp[r["id"]].append(r)
    lw_tpl = {r["entry"]: r for r in tsv(d / "lw_creature_template.tsv")}
    lw_tuning = {r["Entry"]: r["ContentTuningID"] for r in tsv(d / "lw_creature_template_difficulty.tsv")
                 if r["DifficultyID"] == "0"}
    our_tpl = {r["entry"]: r for r in ours(a.stack, f"SELECT entry, name, faction FROM creature_template "
                                                    f"WHERE entry IN ({ids})")}
    spawned = {r["id"] for r in ours(a.stack, f"SELECT DISTINCT id FROM creature WHERE id IN ({ids}) "
                                              f"AND guid NOT BETWEEN {base} AND {last}")}

    meshes, out_sp, report = {}, [], []
    guid = base
    for entry in entries:
        name = our_tpl[entry]["name"]
        if entry in spawned:
            report.append(f"skip\t{entry}\t{name}\talready spawned")
            continue
        points = [(int(r["map"]), float(r["position_x"]), float(r["position_y"]), float(r["position_z"]),
                   r["orientation"], r["spawntimesecs"], r["wander_distance"], "LoreWalker")
                  for r in lw_sp.get(entry, [])]
        if entry in MANUAL:
            m, wander, manual = MANUAL[entry]
            points += [(m, x, y, z, "0", "120", str(wander), src) for x, y, z, src in manual]
        kept, dropped, dups = [], 0, 0
        for m, x, y, z, o, respawn, wander, src in points:
            heights = mesh_heights(meshes, a.mmaps, m, x, y)
            near = min(heights, key=lambda h: abs(h - z), default=None)
            if near is None or abs(near - z) > NAV_SNAP:
                dropped += 1
                continue
            if abs(near - z) > NAV_KEEP:
                z = round(near + 0.1, 3)
            if any(math.dist((x, y, z), p) <= DUP_YD for p in kept):
                dups += 1
                continue
            if guid > last:
                sys.exit("guid range overflow")
            kept.append((x, y, z))
            out_sp.append(dict(zip(SPAWN_COLS, [str(v) for v in (
                guid, entry, m, 0, 0, "0", 0, 0, 0, -1, round(x, 3), round(y, 3), round(z, 3), o, respawn,
                wander, 1 if float(wander) > 0 else 0, 0)])))
            guid += 1
        sources = sorted({p[7] for p in points})
        report.append(f"add\t{entry}\t{name}\t{len(kept)} spawns from {', '.join(sources) or 'nothing'}"
                      f" ({dropped} off the navmesh, {dups} duplicates)")

    faction, tuning = collections.defaultdict(list), collections.defaultdict(list)
    for entry in sorted(set(KILL) | {SUMMONED}, key=int):
        if our_tpl[entry]["faction"] == "35":
            ref = lw_tpl.get(entry, {}).get("faction")
            faction[ref if ref not in (None, "35") else ATTACKABLE_DEFAULT].append(entry)
        tuning[lw_tuning.get(entry, "2677")].append(entry)

    out = ["-- Isle of Dorn (map 2552) and Ringing Deeps (map 2601) quest creatures: spawns, attackable factions and",
           "-- content tuning (quests 78756, 78900, 79725, 79727, 82681, 82682), the Titan Orb gossip (79728) and the",
           "-- Titan Emitter that summons Manifested Protocol (83087).",
           f"-- Generated by contrib/bots/gen_lw_khaz_algar_quest_creatures.py; creature guid block {base}..{last} is",
           "-- reserved to this file.", "",
           f"DELETE FROM `creature` WHERE `guid` BETWEEN {base} AND {last};",
           insert("creature", out_sp, SPAWN_COLS), ""]
    for f, es in sorted(faction.items()):
        out.append(f"UPDATE `creature_template` SET `faction` = {f} WHERE `entry` IN ({', '.join(es)}) AND `faction` = 35;")
    for t, es in sorted(tuning.items()):
        out.append(f"UPDATE `creature_template_difficulty` SET `ContentTuningID` = {t} WHERE `Entry` IN "
                   f"({', '.join(es)}) AND `DifficultyID` = 0 AND `ContentTuningID` = 0;")

    out += ["", "-- Angry Sandsnapper drops the Electric Eel of quest 82682.",
            "UPDATE `creature_template_difficulty` SET `LootID` = 225889 WHERE `Entry` = 225889 AND `DifficultyID` = 0 "
            "AND `LootID` = 0;",
            f"DELETE FROM `creature_loot_template` WHERE `Entry` = 225889 AND `ItemType` = 0 AND `Item` = {LOOT_225889_ITEM};",
            "INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, "
            "`GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES",
            f"(225889, 0, {LOOT_225889_ITEM}, 100, 1, 1, 0, 1, 1, 'Electric Eel');"]

    out += ["", "-- Titan Orb (quest 79728): two gossip options, the second gives the credit.",
            f"UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = {ORB};",
            f"DELETE FROM `creature_template_gossip` WHERE `CreatureID` = {ORB};",
            f"INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES ({ORB}, {ORB_MENU}, 0);",
            f"DELETE FROM `gossip_menu` WHERE `MenuID` IN ({ORB_MENU}, {ORB_MENU2});",
            f"INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES ({ORB_MENU}, 1, 0), ({ORB_MENU2}, 1, 0);",
            f"DELETE FROM `gossip_menu_option` WHERE `MenuID` IN ({ORB_MENU}, {ORB_MENU2});",
            "INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `ActionMenuID`, "
            "`VerifiedBuild`) VALUES",
            f"({ORB_MENU}, 121100, 0, '<Press the middle button.>', {ORB_MENU2}, 0),",
            f"({ORB_MENU2}, 121103, 0, '<Press the right button and then the left button.>', 0, 0);",
            f"DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = {ORB};",
            insert("smart_scripts", [
                smart(ORB, 0, 0, 1, 62, ORB_MENU2, 0, 33, [ORB_CREDIT], 7,
                      "Titan Orb - On Gossip Select - Kill Credit"),
                smart(ORB, 0, 1, 0, 61, 0, 0, 72, [], 7, "Titan Orb - Link - Close Gossip")], SMART_COLS)]

    px, py, pz, po = PROTOCOL_POS
    out += ["", "-- Titan Emitter (quest 83087): using it casts the emitter's spell (the use credit) and summons Manifested Protocol.",
            f"DELETE FROM `gameobject_template` WHERE `entry` = {EMITTER_GO};",
            "INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `Data1`, `Data3`, `Data10`, `AIName`, "
            "`VerifiedBuild`) VALUES",
            f"({EMITTER_GO}, 10, {EMITTER_DISPLAY}, 'Titan Emitter', 1, {EMITTER_QUEST}, 3000, {EMITTER_SPELL}, "
            "'SmartGameObjectAI', 0);",
            f"DELETE FROM `gameobject` WHERE `guid` = {base};",
            "INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, "
            "`rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES",
            f"({base}, {EMITTER_GO}, 2552, '0', {EMITTER_POS[0]}, {EMITTER_POS[1]}, {EMITTER_POS[2]}, 1, 120, 255, 1);",
            f"DELETE FROM `smart_scripts` WHERE `source_type` = 1 AND `entryorguid` = {EMITTER_GO};",
            insert("smart_scripts", [
                smart(EMITTER_GO, 1, 0, 1, 64, 1, 0, 134, [EMITTER_SPELL, 2], 7,
                      "Titan Emitter - On Use - Invoker Cast (triggered: the use is not interrupted)"),
                smart(EMITTER_GO, 1, 1, 0, 61, 0, 0, 12, [SUMMONED, 4, 120000], 8,
                      "Titan Emitter - Link - Summon Manifested Protocol", (px, py, pz, po))], SMART_COLS),
            f"DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = {EMITTER_GO};",
            "INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, "
            "`ConditionTypeOrReference`, `ConditionValue1`, `Comment`) VALUES",
            f"(22, 1, {EMITTER_GO}, 1, 9, {EMITTER_QUEST}, {lit('Titan Emitter - only with The Old Guard active')});"]

    Path(a.out).write_text("\n".join(out) + "\n")
    if a.report:
        Path(a.report).write_text("action\tentry\tname\tdetail\n" + "\n".join(report) + "\n")
    print("\n".join(report), file=sys.stderr)
    print(f"{len(out_sp)} creature spawns", file=sys.stderr)


if __name__ == "__main__":
    main()
