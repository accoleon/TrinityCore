#!/usr/bin/env python3
"""Generate the world migration that gives the talk objectives of Zygor guides their gossip and their credit.

Talk rows: a guide `talk` row names an NPC, a quest objective and the GossipOptionID a player picks. When the
objective is a creature objective (Type 0) that no SmartAI of the NPC credits, the NPC gets
  - UNIT_NPC_FLAG_GOSSIP and AIName SmartAI,
  - a gossip menu (MENU_BASE + entry) with the guide's option id and text, shown while the quest is incomplete,
  - SmartAI: the picked option closes the gossip and credits the objective's creature,
  - a spawn, when we spawn it nowhere: the LoreWalker spawn nearest the guide point within SPAWN_YD, else the guide
    point itself. Only that one spawn is written: LoreWalker's other spawns of an NPC are its other quest phases.
Arrival rows (ARRIVALS): an objective credited by reaching an NPC ("Meet Zul'jarra at ...") is credited by the NPC's
SmartAI when a player on the quest comes within ARRIVAL_YD; a `stay` credit follows STAY_MS later for the players
still within STAY_YD.

z of a spawn: the navmesh surface nearest the LoreWalker z, or nearest the z of the quest's POI point closest to the
guide point. A point with no surface within MESH_YD is reported and not written.

Skipped, with the reason in the report: a quest of SKIP_QUESTS; an objective that is not a creature objective; an NPC
with an AIName, a ScriptName, a gossip menu or smart_scripts rows of another source. The generator's own rows (its comments' prefix,
guid range and menus) are not counted as ours, so a rerun writes the same file.

Usage:
  gen_quest_talk_credits.py --stack NAME --guide "Zul'Aman (Full Zone)" --arrivals --lw-dir DIR --out WORLD.sql [--report FILE.tsv]
  --owner-file names a SQL file that writes creature_template rows of its own: the flags of the NPCs it names go into a
  marked block at its end instead of the output file. A second output file takes its own --tag, --guid-base and --guid-last; --guide repeats.
"""
import argparse
import math
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from gen_lw_objective_gameobjects import by, insert, ours, parse_file  # noqa: E402
from gen_quest_areatrigger_spawns import mesh_heights, ring_heights  # noqa: E402
from wowroot import REPO  # noqa: E402

GUID_BASE, GUID_LAST = 99886000, 99886199
MENU_BASE = 10000000
GREETING = 16777215         # npc_text of the client's default greeting
SPAWN_YD = 25.0
MESH_YD = 5.0
ARRIVAL_YD = 20
STAY_YD = 30
STAY_MS = 10000
TAG = "Quest talk - "
CREDIT_NAME = "Quest talk credit"   # template of a credit creature the world has none for
# Quests whose talk row does more than give a credit: it starts a dungeon run or a fight.
SKIP_QUESTS = {91958: "the option enters a dungeon", 93096: "the option turns the NPC hostile",
               93051: "the option starts a fight", 86692: "the option starts a boss fight we do not have",
               90483: "the option starts a play we do not have",
               **dict.fromkeys((86710, 87254, 87267, 87317, 92166, 93048, 93178, 93180, 93181),
                               "another required objective of the quest has no source")}
# NPC -> BroadcastText.db2 id of its gossip text; others greet with GREETING.
TEXTS = {236590: 283675}
# NPC -> z of the floor the client stands it on, where the navmesh surface lies under it: a spawn below that floor falls out of reach.
FLOOR_Z = {255056: 906.05}
# (quest, credit creature) -> (NPC the player reaches, optional `stay` credit creature)
ARRIVALS = {
    (86653, 236140): (236140, 245697),
    (86683, 245606): (240216, None),
    (86684, 245600): (240033, None),
}
C_COLS = ("guid", "id", "map", "zoneId", "areaId", "spawnDifficulties", "phaseUseFlags", "PhaseId", "PhaseGroup",
          "terrainSwapMap", "modelid", "equipment_id", "position_x", "position_y", "position_z", "orientation",
          "spawntimesecs", "wander_distance", "currentwaypoint", "curHealthPct", "MovementType", "npcflag",
          "unit_flags", "unit_flags2", "unit_flags3", "ScriptName", "StringId", "VerifiedBuild")
S_COLS = ("entryorguid", "source_type", "id", "link", "Difficulties", "event_type", "event_phase_mask", "event_chance",
          "event_flags", "event_param1", "event_param2", "event_param3", "event_param4", "event_param5",
          "event_param_string", "action_type", "action_param1", "action_param2", "action_param3", "action_param4",
          "action_param5", "action_param6", "action_param7", "action_param_string", "target_type", "target_param1",
          "target_param2", "target_param3", "target_param4", "target_param_string", "target_x", "target_y", "target_z",
          "target_o", "comment")
K_COLS = ("SourceTypeOrReferenceId", "SourceGroup", "SourceEntry", "SourceId", "ElseGroup", "ConditionTypeOrReference",
          "ConditionTarget", "ConditionValue1", "ConditionValue2", "ConditionValue3", "ConditionStringValue1",
          "NegativeCondition", "ErrorType", "ErrorTextId", "ScriptName", "Comment")
O_COLS = ("MenuID", "GossipOptionID", "OptionID", "OptionNpc", "OptionText", "OptionBroadcastTextID", "Language", "Flags",
          "ActionMenuID", "ActionPoiID", "GossipNpcOptionID", "BoxCoded", "BoxMoney", "BoxText", "BoxBroadcastTextID",
          "SpellID", "OverrideIconID", "VerifiedBuild")
CREDIT, CLOSE, TIMED = 33, 72, 67
SELECT, LINK, LOS, TIMED_EVENT = 62, 61, 10, 59
INVOKER, PLAYERS_NEAR = 7, 18


def creature_row(guid, entry, map_id, x, y, z, o, equip, wander=0, respawn=300):
    return dict(zip(C_COLS, map(lambda v: None if v is None else str(v), (
        guid, entry, map_id, 0, 0, "0", 0, 0, 0, -1, 0, equip, x, y, round(z, 3), o, respawn, wander, 0, None,
        1 if wander else 0, None, None, None, None, "", None, 0))))


def smart(entry, rid, link, event, params, action, aparams, target, tparams, comment):
    ep = (list(params) + [0] * 5)[:5]
    ap = (list(aparams) + [0] * 7)[:7]
    tp = (list(tparams) + [0] * 4)[:4]
    vals = [entry, 0, rid, link, "", event, 0, 100, 0, *ep, "", action, *ap, None, target, *tp, None, 0, 0, 0, 0, comment]
    return dict(zip(S_COLS, (None if v is None else str(v) for v in vals)))


def condition(source, group, entry, quest, comment):
    vals = (source, group, entry, 0, 0, 47, 0, quest, 8, 0, "", 0, 0, 0, "", comment)
    return dict(zip(K_COLS, map(str, vals)))


def surface(meshes, map_id, x, y, near):
    mmaps = str(REPO / "data/mmaps")
    hs = mesh_heights(meshes, mmaps, map_id, x, y)
    if near is None:
        return hs[0] if len(hs) == 1 else None
    for found in (hs, ring_heights(meshes, mmaps, map_id, x, y)):
        found = [h for h in found if abs(h - near) <= MESH_YD]
        if found:
            return min(found, key=lambda h: abs(h - near))
    return None


def main():
    global TAG, GUID_BASE, GUID_LAST, ARRIVALS
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--guide", required=True, action="append")
    ap.add_argument("--tag", default=TAG, help="prefix of the script comments that mark this file's rows")
    ap.add_argument("--guid-base", type=int, default=GUID_BASE)
    ap.add_argument("--guid-last", type=int, default=GUID_LAST)
    ap.add_argument("--arrivals", action="store_true", help="write the ARRIVALS rows")
    ap.add_argument("--owner-file", action="append", default=[])
    ap.add_argument("--skip-quests", default="")
    ap.add_argument("--lw-dir", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report")
    a = ap.parse_args()
    TAG, GUID_BASE, GUID_LAST = a.tag, a.guid_base, a.guid_last
    if not a.arrivals:
        ARRIVALS = {}
    skip = {**SKIP_QUESTS, **{int(q): "left out by --skip-quests" for q in a.skip_quests.split(",") if q}}
    like = " OR ".join("s.guide LIKE '%{}'".format(g.replace("'", "_")) for g in a.guide)

    rows = ours(a.stack, f"""SELECT s.id, s.quest_id, s.npc_id, s.gossip_option_id, s.gossip_option_text, s.map_id,
            s.world_x, s.world_y, (SELECT CONCAT(o.Type, ':', o.ObjectID) FROM world.quest_objectives o
              WHERE o.QuestID = s.quest_id AND (o.Flags & 8) = 0 AND (SELECT COUNT(*) FROM world.quest_objectives p
                WHERE p.QuestID = o.QuestID AND (p.Flags & 8) = 0 AND (p.`Order` < o.`Order`
                  OR (p.`Order` = o.`Order` AND p.StorageIndex < o.StorageIndex))) + 1 = s.objective_index LIMIT 1) AS obj
        FROM bot_guide_step s WHERE s.source = 'zygor' AND ({like}) AND s.action = 'talk'
          AND s.gossip_option_id IS NOT NULL AND s.objective_index IS NOT NULL ORDER BY s.id""", "characters")
    if not rows:
        sys.exit("the guide has no talk rows with a gossip option")
    ids = ", ".join(sorted({r["npc_id"] for r in rows} | {str(n) for n, _ in ARRIVALS.values()}, key=int))
    quests = ", ".join(sorted({r["quest_id"] for r in rows}, key=int))
    tpl = {r["entry"]: r for r in ours(a.stack, f"SELECT entry, name, AIName, ScriptName FROM creature_template WHERE entry IN ({ids})")}
    foreign = {r["entryorguid"] for r in ours(a.stack, f"SELECT DISTINCT entryorguid FROM smart_scripts WHERE source_type = 0 "
                                              f"AND entryorguid IN ({ids}) AND comment NOT LIKE '{TAG}%'")}
    own = {r["entryorguid"] for r in ours(a.stack, f"SELECT DISTINCT entryorguid FROM smart_scripts WHERE source_type = 0 "
                                          f"AND entryorguid IN ({ids}) AND comment LIKE '{TAG}%'")}
    menus_of = {r["CreatureID"] for r in ours(a.stack, "SELECT DISTINCT CreatureID FROM creature_template_gossip WHERE MenuID <> 0 "
                                              f"AND MenuID <> CreatureID + {MENU_BASE} AND CreatureID IN ({ids})")}
    spawned = {r["id"] for r in ours(a.stack, f"SELECT DISTINCT id FROM creature WHERE id IN ({ids}) AND guid NOT BETWEEN {GUID_BASE} AND {GUID_LAST}")}
    equip = {r["CreatureID"] for r in ours(a.stack, f"SELECT DISTINCT CreatureID FROM creature_equip_template WHERE ID = 1 AND CreatureID IN ({ids})")}
    poi = by(ours(a.stack, f"SELECT p.QuestID, i.MapID, p.X, p.Y, p.Z FROM quest_poi_points p JOIN quest_poi i ON i.QuestID = p.QuestID "
                           f"AND i.Idx1 = p.Idx1 WHERE p.QuestID IN ({quests}) AND p.Z <> 0"), "QuestID")
    lw_sp = by(parse_file(Path(a.lw_dir) / "lw_creature.tsv"), "id")

    report, npcs, credited = [], {}, set()
    for r in rows:
        entry, quest = r["npc_id"], r["quest_id"]
        t = tpl.get(entry)
        tag = f"{quest}\t{entry}\t{t['name'] if t else ''}\t{r['gossip_option_id']}"
        reason = None
        if int(quest) in skip:
            reason = skip[int(quest)]
        elif not t:
            reason = "no creature_template"
        elif not r["obj"] or not r["obj"].startswith("0:"):
            reason = f"objective {r['obj']} is not a creature objective"
        elif t["ScriptName"] or entry in foreign or (t["AIName"] and entry not in own):
            reason = "the NPC has a script"
        elif entry in menus_of and entry not in own:
            reason = "the NPC has a gossip menu"
        if reason:
            report.append(f"skip\t{tag}\t{reason}")
            continue
        key = (entry, r["gossip_option_id"])
        if key in credited:
            continue
        credited.add(key)
        npcs.setdefault(entry, []).append(r)

    out_c, out_opt, out_smart, out_cond = [], [], [], []
    meshes, guid = {}, GUID_BASE
    placed = {}
    for entry in sorted(npcs, key=int):
        r = npcs[entry][0]
        x, y, m = float(r["world_x"]), float(r["world_y"]), int(r["map_id"])
        note = "spawned already"
        if entry not in spawned:
            near = [s for s in lw_sp.get(entry, []) if int(s["map"]) == m
                    and math.dist((x, y), (float(s["position_x"]), float(s["position_y"]))) <= SPAWN_YD]
            if near:
                s = min(near, key=lambda s: math.dist((x, y), (float(s["position_x"]), float(s["position_y"]))))
                x, y, o, ref = float(s["position_x"]), float(s["position_y"]), s["orientation"], float(s["position_z"])
                note = f"LoreWalker spawn {s['guid']}"
            else:
                pts = [p for p in poi.get(r["quest_id"], []) if int(p["MapID"]) == m]
                p = min(pts, key=lambda p: math.dist((x, y), (float(p["X"]), float(p["Y"]))), default=None)
                ok = p and math.dist((x, y), (float(p["X"]), float(p["Y"]))) <= SPAWN_YD
                o, ref = "0", float(p["Z"]) if ok else None
                note = f"guide point of row {r['id']}, z near " + (f"POI {ref:g}" if ok else "the only surface")
            z = FLOOR_Z.get(int(entry)) or surface(meshes, m, x, y, ref)
            if z is None:
                for q in npcs[entry]:
                    report.append(f"skip\t{q['quest_id']}\t{entry}\t{tpl[entry]['name']}\t{q['gossip_option_id']}\tno navmesh surface near z {ref}")
                continue
            out_c.append(creature_row(guid, entry, m, x, y, z, o, 1 if entry in equip else 0))
            note += f" -> ({x:g}, {y:g}, {z:.2f})"
            guid += 1
        menu = MENU_BASE + int(entry)
        placed[entry] = menu
        for i, q in enumerate(npcs[entry]):
            credit = q["obj"].split(":")[1]
            name = tpl[entry]["name"]
            out_opt.append(dict(zip(O_COLS, (str(menu), q["gossip_option_id"], str(i), "0", q["gossip_option_text"], "0", "0",
                                             "1", "0", "0", None, "0", "0", None, "0", None, None, "0"))))
            out_cond.append(condition(15, menu, i, q["quest_id"], f"{TAG}{name} shows option {i} while quest {q['quest_id']} is incomplete"))
            rid = i * 10
            out_smart.append(smart(entry, rid, rid + 1, SELECT, (menu, i), CLOSE, (), INVOKER, (), f"{TAG}{name} - On gossip option {i} - Close gossip"))
            out_smart.append(smart(entry, rid + 1, 0, LINK, (), CREDIT, (credit,), INVOKER, (), f"{TAG}{name} - On link - Credit of quest {q['quest_id']}"))
            report.append(f"add\t{q['quest_id']}\t{entry}\t{name}\t{q['gossip_option_id']}\tcredit {credit}; {note}")

    arrival_npcs = set()
    for (quest, credit), (npc, stay) in ARRIVALS.items():
        npc = str(npc)
        name = tpl[npc]["name"]
        if npc in foreign:
            report.append(f"skip\t{quest}\t{npc}\t{name}\t\tthe NPC has a script")
            continue
        arrival_npcs.add(npc)
        out_smart.append(smart(npc, 100, 101 if stay else 0, LOS, (1, ARRIVAL_YD, 1000, 1000, 1), CREDIT, (credit,), INVOKER, (),
                               f"{TAG}{name} - A player on quest {quest} within {ARRIVAL_YD} yd - Arrival credit"))
        out_cond.append(condition(22, 101, npc, quest, f"{TAG}{name} - arrival credit only on quest {quest}"))
        if stay:
            out_smart.append(smart(npc, 101, 0, LINK, (), TIMED, (1, STAY_MS, STAY_MS, 0, 0, 100), 1, (), f"{TAG}{name} - On link - Start the stay timer"))
            out_smart.append(smart(npc, 102, 0, TIMED_EVENT, (1,), CREDIT, (stay,), PLAYERS_NEAR, (STAY_YD,), f"{TAG}{name} - On stay timer - Credit the players still near"))
        report.append(f"add\t{quest}\t{npc}\t{name}\t\tarrival credit {credit}" + (f", stay credit {stay}" if stay else ""))

    if guid - 1 > GUID_LAST:
        sys.exit("guid range overflow")
    gossip = sorted(placed, key=int)
    every = sorted(set(placed) | arrival_npcs, key=int)
    menus = ", ".join(str(placed[e]) for e in gossip)
    texts = {int(e): MENU_BASE + int(e) for e in gossip if int(e) in TEXTS}
    def flags(entries):
        talk = ", ".join(e for e in entries if e in placed)
        return ([f"UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` IN ({talk});"] if talk else []) + [
            f"UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN ({', '.join(entries)});"]

    mark, free = f"\n-- {TAG.removesuffix(' - ')}: gossip and SmartAI of the NPCs above (gen_quest_talk_credits.py).\n", list(every)
    for f in map(Path, a.owner_file):
        text = f.read_text().split(mark)[0]
        named = set(re.findall(r"\d+", " ".join(re.findall(r"UPDATE `creature_template` SET .*? WHERE `entry` ?(?:=|IN) ?([^;]*);", text))))
        mine = [e for e in free if e in named]
        free = [e for e in free if e not in named]
        f.write_text(text + (mark + "\n".join(flags(mine)) + "\n" if mine else ""))
    out = ["-- The talk and arrival objectives of a guide's quests: the NPC's spawn, gossip option and kill credit.",
           "-- Generated by contrib/bots/gen_quest_talk_credits.py.", "",
           f"DELETE FROM `creature` WHERE `guid` BETWEEN {GUID_BASE} AND {GUID_LAST};"]
    if out_c:
        out.append(insert("creature", out_c, C_COLS))
    # SmartAIMgr drops a credit action whose creature has no template.
    credits = ", ".join(sorted({s["action_param1"] for s in out_smart if s["action_type"] == str(CREDIT)}, key=int))
    have = {r["entry"] for r in ours(a.stack, f"SELECT entry FROM creature_template WHERE entry IN ({credits}) AND name <> '{CREDIT_NAME}'")}
    bare = [c for c in credits.split(", ") if c not in have]
    if bare:
        out += ["", f"DELETE FROM `creature_template` WHERE `entry` IN ({', '.join(bare)});",
                "INSERT INTO `creature_template` (`entry`, `name`, `faction`, `unit_class`, `type`) VALUES\n"
                + ",\n".join(f"({c}, '{CREDIT_NAME}', 35, 1, 10)" for c in bare) + ";"]
    out += ["", *flags(free), ""]
    if texts:
        out.append(f"DELETE FROM `npc_text` WHERE `ID` IN ({', '.join(map(str, texts.values()))});")
        out.append("INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES\n"
                   + ",\n".join(f"({t}, 1, {TEXTS[e]}, 0)" for e, t in texts.items()) + ";")
    out += [f"DELETE FROM `gossip_menu` WHERE `MenuID` IN ({menus});",
            "INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES\n"
            + ",\n".join(f"({placed[e]}, {texts.get(int(e), GREETING)}, 0)" for e in gossip) + ";",
            f"DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN ({', '.join(gossip)});",
            "INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES\n"
            + ",\n".join(f"({e}, {placed[e]}, 0)" for e in gossip) + ";",
            f"DELETE FROM `gossip_menu_option` WHERE `MenuID` IN ({menus});", insert("gossip_menu_option", out_opt, O_COLS), "",
            f"DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN ({menus});",
            *([f"DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceEntry` IN ({', '.join(every)});"]
              if arrival_npcs else []),
            insert("conditions", out_cond, K_COLS), "",
            f"DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN ({', '.join(every)});",
            insert("smart_scripts", sorted(out_smart, key=lambda s: (int(s["entryorguid"]), int(s["id"]))), S_COLS)]
    Path(a.out).write_text("\n".join(out) + "\n")
    if a.report:
        Path(a.report).write_text("action\tquest\tnpc\tname\toption\tdetail\n" + "\n".join(report) + "\n")
    print(f"{len(gossip)} talk NPCs, {len(out_opt)} options, {len(out_c)} spawns, {len(arrival_npcs)} arrival NPCs", file=sys.stderr)


if __name__ == "__main__":
    main()
