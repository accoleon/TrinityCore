#!/usr/bin/env python3
"""Generate the world migration that ports the objective targets of named quests from exported LoreWalker files.

For every objective of --quests whose target we spawn nowhere, and that LoreWalker spawns on --map:
  - Type 0 (creature) with a LoreWalker faction that is neither 0 nor 35: a kill target. Its spawns, our template's
    faction (only when ours is 0 or 35) and its creature_template_difficulty values (only when ours has no ContentTuningID);
  - Type 0 whose LoreWalker SmartAI credits the creature itself on gossip hello and despawns it: a rescue target. Its
    spawns, the gossip flag and that SmartAI, run only for a player on the quest;
  - Type 2 (gameobject): its spawns;
  - Type 1 (item): the spawns of the quest chest that holds it (gameobject_questitem) and the loot row under the
    chest's loot id (Data1, else the personal loot id Data30).
LoreWalker's phases have no definition in our world, so a spawn is written in phase 0, the phase every player sees.

z: the navmesh surface nearest LoreWalker's z replaces it when the two differ by more than Z_TOL; a spawn with no surface
within MESH_YD keeps no floor and is dropped. Spawns of one entry within DUP_YD of each other are one spawn.
FIX corrects single LoreWalker spawns, keyed by guid: (x, y, z) moves it, None drops it.
Every added, moved, dropped and skipped row is in the report with its reason.

--lw-dir holds `mysql -B` exports: lw_creature.tsv, lw_creature_template.tsv, lw_creature_template_difficulty.tsv,
lw_smart_scripts.tsv, lw_gameobject.tsv, lw_gameobject_template.tsv.

Usage:
  gen_lw_quest_targets.py --stack NAME --map 0 --quests 86711,86717 --lw-dir DIR --out WORLD.sql [--report FILE.tsv]
"""
import argparse
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from gen_lw_objective_gameobjects import by, insert, ours, parse_file, well_formed  # noqa: E402
from gen_quest_talk_credits import C_COLS, K_COLS, MESH_YD, S_COLS, condition, creature_row, smart, surface  # noqa: E402

GUID_BASE, GUID_LAST = 99887000, 99888999
TAG = "Quest target - "
DUP_YD = 1.0
Z_TOL = 2.0
RESCUE_RESPAWN_S = 20
G_COLS = ("guid", "id", "map", "zoneId", "areaId", "spawnDifficulties", "phaseUseFlags", "PhaseId", "PhaseGroup",
          "terrainSwapMap", "position_x", "position_y", "position_z", "orientation", "rotation0", "rotation1", "rotation2",
          "rotation3", "spawntimesecs", "animprogress", "state", "ScriptName", "StringId", "VerifiedBuild")
AMANI_ZAR = "a refugee's pack in Amani'Zar Village, not the quest's packs in Atal'Aman"
FIX = {
    # The third drum: the quest's POI point and both guides put it at the south gate, LoreWalker in the hub.
    "990000000101167835": ((5031.73, -6408.47, 180.43), "quest_poi and guide position of the third drum"),
    "990000000101167833": (None, "one weapon rack in the friendly hub, outside the objective's area"),
    **{str(990000000101167857 + i): (None, AMANI_ZAR) for i in range(6)},
    **{g: (None, "decoration packs away from the objective's points")
       for g in ("990000000101170088", "990000000101170089", "990000000101170091", "990000000101170092",
                 "990000000101170094", "990000000101169312")},
}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--map", type=int, required=True)
    ap.add_argument("--quests", required=True)
    ap.add_argument("--lw-dir", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report")
    a = ap.parse_args()
    d = Path(a.lw_dir)

    objs = ours(a.stack, f"SELECT ID, QuestID, Type, ObjectID FROM quest_objectives WHERE Type IN (0, 1, 2) "
                         f"AND QuestID IN ({a.quests}) ORDER BY QuestID, ID")
    lw_c = by([r for r in parse_file(d / "lw_creature.tsv") if r["map"] == str(a.map)], "id")
    lw_ct = {r["entry"]: r for r in parse_file(d / "lw_creature_template.tsv")}
    lw_cd = {r["Entry"]: r for r in parse_file(d / "lw_creature_template_difficulty.tsv") if r["DifficultyID"] == "0"}
    lw_smart = by([r for r in parse_file(d / "lw_smart_scripts.tsv") if r["source_type"] == "0"], "entryorguid")
    lw_g = by([r for r in parse_file(d / "lw_gameobject.tsv") if r["map"] == str(a.map)], "id")
    lw_gt = {r["entry"]: r for r in parse_file(d / "lw_gameobject_template.tsv")}
    cids = ", ".join(sorted({o["ObjectID"] for o in objs if o["Type"] == "0"}, key=int)) or "0"
    items = ", ".join(sorted({o["ObjectID"] for o in objs if o["Type"] == "1"}, key=int)) or "0"
    chests = by(ours(a.stack, f"SELECT GameObjectEntry, ItemId FROM gameobject_questitem WHERE ItemId IN ({items})"), "ItemId")
    gids = ", ".join(sorted({o["ObjectID"] for o in objs if o["Type"] == "2"} | {r["GameObjectEntry"] for c in chests.values() for r in c}, key=int)) or "0"
    ct = {r["entry"]: r for r in ours(a.stack, f"SELECT entry, name, faction, AIName, ScriptName FROM creature_template WHERE entry IN ({cids})")}
    gt = {r["entry"]: r for r in ours(a.stack, f"SELECT entry, type, name, Data1, Data30 FROM gameobject_template WHERE entry IN ({gids})")}
    mine = f"guid NOT BETWEEN {GUID_BASE} AND {GUID_LAST}"
    have_c = {r["id"] for r in ours(a.stack, f"SELECT DISTINCT id FROM creature WHERE id IN ({cids}) AND {mine}")}
    have_g = {r["id"] for r in ours(a.stack, f"SELECT DISTINCT id FROM gameobject WHERE id IN ({gids}) AND {mine}")}
    equip = {r["CreatureID"] for r in ours(a.stack, f"SELECT DISTINCT CreatureID FROM creature_equip_template WHERE ID = 1 AND CreatureID IN ({cids})")}

    report, meshes = [], {}
    out_c, out_g, sql_t, out_smart, out_cond, loot = [], [], [], [], [], []

    def spots(rows, tag):
        kept = []
        for s in rows:
            x, y, z = (float(s["position_" + k]) for k in "xyz")
            fixed = FIX.get(s["guid"])
            if fixed and fixed[0] is None:
                report.append(f"drop\t{tag}\tLoreWalker {s['guid']}: {fixed[1]}")
                continue
            if fixed:
                x, y, z = fixed[0]
                report.append(f"move\t{tag}\tLoreWalker {s['guid']} -> ({x}, {y}, {z}): {fixed[1]}")
            if any(math.dist((x, y, z), k[1]) < DUP_YD for k in kept):
                report.append(f"drop\t{tag}\tLoreWalker {s['guid']}: the same spot as another of its spawns")
                continue
            h = surface(meshes, a.map, x, y, z)
            if h is None:
                report.append(f"drop\t{tag}\tLoreWalker {s['guid']} ({x}, {y}, {z}): no navmesh surface within {MESH_YD:g} yd")
                continue
            if abs(h - z) > Z_TOL:
                report.append(f"move\t{tag}\tLoreWalker {s['guid']} z {z} -> {h:.2f} (navmesh)")
                z = h
            kept.append((s, (x, y, z)))
        return kept

    def add_go(entry, tag):
        t = gt[entry]
        for s, (x, y, z) in spots([r for r in lw_g[entry] if well_formed(r)], tag):
            row = {c: s[c] for c in G_COLS if c in s}
            row.update(guid=str(GUID_BASE + len(out_g)), position_x=str(x), position_y=str(y), position_z=str(round(z, 3)),
                       zoneId="0", areaId="0", spawnDifficulties="0", phaseUseFlags="0", PhaseId="0", PhaseGroup="0",
                       terrainSwapMap="-1", ScriptName="", StringId=None, VerifiedBuild="0")
            out_g.append(row)
        if n := sum(r["id"] == entry for r in out_g):
            report.append(f"add\t{tag}\t{n} spawns of gameobject type {t['type']}")

    done = set()
    for o in objs:
        entry, quest = o["ObjectID"], o["QuestID"]
        if o["Type"] == "0":
            tag = f"{quest}\t{entry}\t{ct.get(entry, {}).get('name', '')}"
            if entry in done:
                continue
            done.add(entry)
            if entry in have_c:
                report.append(f"skip\t{tag}\twe already spawn it")
                continue
            if entry not in ct or entry not in lw_c or entry not in lw_ct:
                report.append(f"skip\t{tag}\tno LoreWalker spawn or template in the export")
                continue
            hostile = lw_ct[entry]["faction"] not in ("0", "35")
            sm = lw_smart.get(entry, [])
            rescue = any(r["event_type"] == "64" and r["action_type"] == "33" and r["action_param1"] == entry for r in sm) \
                and any(r["action_type"] == "41" for r in sm)
            if not hostile and not rescue:
                report.append(f"skip\t{tag}\tneither hostile nor a rescue target: a talk or script credit")
                continue
            if ct[entry]["ScriptName"] or (rescue and ct[entry]["AIName"] not in ("", "SmartAI")):
                report.append(f"skip\t{tag}\tthe template has a script")
                continue
            n = 0
            for s, (x, y, z) in spots(lw_c[entry], tag):
                wander = float(s["wander_distance"])
                out_c.append(creature_row(GUID_BASE + len(out_c), entry, a.map, x, y, z, s["orientation"],
                                          1 if entry in equip else 0, f"{wander:g}" if wander else 0, s["spawntimesecs"]))
                n += 1
            cd = lw_cd[entry]
            if hostile:
                sql_t.append(f"UPDATE `creature_template` SET `faction` = {lw_ct[entry]['faction']}, `BaseAttackTime` = 2000 WHERE `entry` = {entry} AND `faction` IN (0, 35);")
            else:
                name = ct[entry]["name"]
                sql_t.append(f"UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = {entry};")
                out_smart.append(smart(entry, 0, 1, 64, (), 72, (), 7, (), f"{TAG}{name} - On gossip hello - Close gossip"))
                out_smart.append(smart(entry, 1, 2, 61, (), 33, (entry,), 7, (), f"{TAG}{name} - On link - Credit of quest {quest}"))
                out_smart.append(smart(entry, 2, 0, 61, (), 41, (1, RESCUE_RESPAWN_S), 1, (), f"{TAG}{name} - On link - Despawn, back in {RESCUE_RESPAWN_S} s"))
                out_cond.append(condition(22, 1, entry, quest, f"{TAG}{name} - rescued only on quest {quest}"))
            sql_t.append("UPDATE `creature_template_difficulty` SET " + ", ".join(f"`{c}` = {float(cd[c]):g}" for c in (
                "ContentTuningID", "HealthScalingExpansion", "HealthModifier", "ManaModifier", "ArmorModifier", "DamageModifier"))
                + f" WHERE `Entry` = {entry} AND `DifficultyID` = 0;")
            report.append(f"add\t{tag}\t{n} spawns, " + (f"hostile faction {lw_ct[entry]['faction']}" if hostile else "rescued by gossip")
                          + f", ContentTuningID {cd['ContentTuningID']}")
        else:
            entries = [entry] if o["Type"] == "2" else [r["GameObjectEntry"] for r in chests.get(entry, [])]
            if not entries:
                report.append(f"skip\t{quest}\t{entry}\t\tno quest chest holds the item")
            for e in entries:
                tag = f"{quest}\t{e}\t{gt.get(e, {}).get('name', '')}"
                if e in done:
                    continue
                done.add(e)
                if e in have_g:
                    report.append(f"skip\t{tag}\twe already spawn it")
                elif e not in gt or e not in lw_g or lw_gt.get(e, {}).get("type") != gt[e]["type"]:
                    report.append(f"skip\t{tag}\tno LoreWalker spawn or matching template in the export")
                else:
                    add_go(e, tag)
                    if o["Type"] == "1":
                        t = gt[e]
                        lid = t["Data1"] if t["Data1"] != "0" else t["Data30"]
                        if lid == "0":
                            report.append(f"note\t{tag}\tno loot id: item {entry} has no source")
                        else:
                            loot.append((lid, entry))
                            report.append(f"add\t{tag}\tloot {lid}: item {entry}")

    if len(out_c) > GUID_LAST - GUID_BASE or len(out_g) > GUID_LAST - GUID_BASE:
        sys.exit("guid range overflow")
    out = ["-- Objective targets of quests: creature and gameobject spawns, hostility and level scaling of kill targets, the",
           "-- rescue of friendly targets and quest chest loot, ported from LoreWalker.",
           "-- Generated by contrib/bots/gen_lw_quest_targets.py.", "",
           f"DELETE FROM `creature` WHERE `guid` BETWEEN {GUID_BASE} AND {GUID_LAST};"]
    if out_c:
        out.append(insert("creature", out_c, C_COLS))
    out += ["", f"DELETE FROM `gameobject` WHERE `guid` BETWEEN {GUID_BASE} AND {GUID_LAST};"]
    if out_g:
        out.append(insert("gameobject", out_g, G_COLS))
    out += [""] + sql_t
    if out_smart:
        e = ", ".join(sorted({r["entryorguid"] for r in out_smart}, key=int))
        out += ["", f"DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN ({e});", insert("smart_scripts", out_smart, S_COLS),
                f"DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceEntry` IN ({e});", insert("conditions", out_cond, K_COLS)]
    if loot:
        pairs = ", ".join(f"({lid}, 0, {i})" for lid, i in loot)
        out += ["", f"DELETE FROM `gameobject_loot_template` WHERE (`Entry`, `ItemType`, `Item`) IN ({pairs});",
                "INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`) VALUES\n"
                + ",\n".join(f"({lid}, 0, {i}, 100, 1, 1, 0, 1, 1)" for lid, i in loot) + ";"]
    Path(a.out).write_text("\n".join(out) + "\n")
    if a.report:
        Path(a.report).write_text("action\tquest\tentry\tname\tdetail\n" + "\n".join(report) + "\n")
    print(f"{len(out_c)} creature spawns, {len(out_g)} gameobject spawns, {len(loot)} loot rows", file=sys.stderr)


if __name__ == "__main__":
    main()
