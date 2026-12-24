#!/usr/bin/env python3
"""Generate the world SQL that gives quest objectives a source at the guides' own map points.

Input: the findings of `tools/quest-audit/quest-audit check ... --json`. --sources items handles two kinds:
  chest_no_loot         a chest gameobject_questitem names, without a loot row or a spawn: a quest-only loot row under the
                        chest's loot id (chestPersonalLoot, chestLoot, else its entry as chestLoot) and spawns;
  item_source_no_spawn  the creatures whose loot gives the item have no spawn: spawns, faction 14 where the template
                        carries the friendly placeholder 35, and ZONE_TUNING where it has no content tuning.
--sources objects handles one:
  target_no_spawn       an unspawned goober (gameobject type 10) whose click credits the objective: spawns.
--sources kills handles one:
  target_no_spawn       the unspawned creatures of a guide's kill row that no talk row names: spawns, faction and tuning as
                        for an item's creatures.

Points: Wowhead's (spawn-scout's page cache, never fetched here), else the world points of every guide row of the same quest
and objective. Points are approximate: a few yards for Wowhead's and the guides'. An objective that needs more sources than it
has points gets a ring of them around each point. The z is the navmesh layer nearest a
height known there: the quest's own quest_poi_points within POI_YD, else the closest spawn or point of any quest,
else the closest spawn;
a place without navmesh, or more than --max-dz from that height (twice that for an objective's only point), is dropped.
An objective that needs one item gets no ring. A creature closer than
SERVICE_YD to a quest giver, vendor, flight master or innkeeper is dropped. An entry we already spawn gets no spawn.

Usage (spawn-scout needs click):
  uv run --with click python3 gen_guide_point_quest_sources.py --stack live --findings F.json --maps 0,2694,2771
      --guid-base N --guid-last N --out WORLD.sql --templates-out T.sql --report FILE.tsv [--skip-quests Q1,Q2]
"""
import argparse
import collections
import json
import math
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from gen_lw_objective_gameobjects import insert, ours  # noqa: E402
from gen_wowhead_quest_spawns import load_scout  # noqa: E402
from nav_height import NavHeight  # noqa: E402

RING_YD = {"gameobject": 7.0, "creature": 20.0}   # creatures farther apart than they help each other
ZONE_TUNING = 3321   # ContentTuning of the Midnight zones: level 80 to 90, the level of the player
SERVICE_FLAGS = 2 | 128 | 8192 | 65536   # quest giver, vendor, flight master, innkeeper
SERVICE_YD = 25.0
GUIDE_YD = 60.0
POI_YD = 60.0
SPARE = 1.5          # sources per needed item
MAX_SOURCES = 24     # spawns of one objective at most


def places(points, want, yd):
    """The points, then rings of six around them until `want` places are there."""
    for p in points:
        yield p
    n = len(points)
    for ring in (1, 2, 3):
        for step in range(6):
            for x, y in points:
                if n >= want:
                    return
                a = math.pi / 3 * step + ring * 0.5
                yield x + yd * ring * math.cos(a), y + yd * ring * math.sin(a)
                n += 1


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--findings", required=True)
    ap.add_argument("--sources", choices=("items", "objects", "kills"), default="items")
    ap.add_argument("--maps", required=True)
    ap.add_argument("--guid-base", type=int, required=True)
    ap.add_argument("--guid-last", type=int, required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--templates-out", default="/dev/null", help="the creature_template and _difficulty statements")
    ap.add_argument("--report", required=True)
    ap.add_argument("--skip-quests", default="")
    ap.add_argument("--max-dz", type=float, default=25.0)
    a = ap.parse_args()
    maps = [int(m) for m in a.maps.split(",")]
    skip = {int(q) for q in a.skip_quests.split(",") if q}

    work, objects = {}, a.sources == "objects"
    wanted = json.loads(Path(a.findings).read_text())["findings"]
    if objects:
        goobers = {int(r["entry"]) for r in ours(a.stack, "SELECT entry FROM gameobject_template WHERE type = 10")}
        for f in wanted:
            ents = [int(e) for e in re.findall(r"gameobject (\d+)", f["evidence"]) if int(e) in goobers]
            if f["blocks"] and f["quest"] not in skip and f["kind"] == "target_no_spawn" and ents:
                work[f["quest"], f["objective_index"], f["object_id"]] = ("gameobject", list(dict.fromkeys(ents)), f["title"])
    if a.sources == "kills":
        actions = collections.defaultdict(set)
        for r in ours(a.stack, "SELECT DISTINCT quest_id q, objective_index o, action a FROM characters.bot_guide_step "
                               "WHERE objective_index IS NOT NULL AND quest_id IS NOT NULL"):
            actions[r["q"], r["o"]].add(r["a"])
        for f in wanted:
            acts = actions[str(f["quest"]), str(f["objective_index"])]
            ents = [int(e) for e in re.findall(r"creature (\d+)", f["evidence"].partition("no spawn or summon of")[2])]
            if (f["blocks"] and f["quest"] not in skip and f["kind"] == "target_no_spawn" and ents
                    and "kill" in acts and "talk" not in acts):
                work[f["quest"], f["objective_index"], f["object_id"]] = ("creature", list(dict.fromkeys(ents)), f["title"])
    for f in wanted if a.sources == "items" else []:
        if f["blocks"] and f["quest"] not in skip and (f["kind"] == "chest_no_loot"
                                                       or f["level"] == "certain" and f["kind"] == "item_source_no_spawn"):
            kind = "gameobject" if f["kind"] == "chest_no_loot" else "creature"
            ents = [int(e) for k, e in re.findall(r"(gameobject|creature) (\d+)", f["evidence"]) if k == kind]
            work[f["quest"], f["objective_index"], f["object_id"]] = (kind, list(dict.fromkeys(ents)), f["title"])
    quests = ",".join(str(q) for q in sorted({k[0] for k in work}))
    amount = collections.Counter()
    for r in ours(
        a.stack, f"SELECT QuestID, ObjectID, Amount FROM quest_objectives WHERE Type {'= 1' if a.sources == 'items' else '<> 1'} AND QuestID IN ({quests})"):
        key = int(r["QuestID"]), int(r["ObjectID"])
        amount[key] = max(amount[key], int(r["Amount"]))
    guide = collections.defaultdict(list)
    for r in ours(a.stack, "SELECT DISTINCT quest_id q, objective_index o, map_id m, ROUND(world_x, 1) x, ROUND(world_y, 1) y "
                           f"FROM characters.bot_guide_step WHERE quest_id IN ({quests}) AND world_x IS NOT NULL "
                           "AND action IN ('kill', 'collect', 'click', 'objective', 'use') ORDER BY 1, 2, 3, 4, 5"):
        if r["o"] not in (None, "NULL"):
            guide[int(r["q"]), int(r["o"]), int(r["m"])].append((float(r["x"]), float(r["y"])))
    gos = sorted({e for k, es, _ in work.values() if k == "gameobject" for e in es})
    crs = sorted({e for k, es, _ in work.values() if k == "creature" for e in es})
    chest = {int(r["entry"]): r for r in ours(
        a.stack, "SELECT entry, Data1, Data30 FROM gameobject_template WHERE type = 3 AND entry IN (%s)" % ",".join(map(str, gos or [0])))}
    mine = f"guid NOT BETWEEN {a.guid_base} AND {a.guid_last}"
    spawned = {k: {int(r["id"]) for r in ours(a.stack, f"SELECT DISTINCT id FROM {k} WHERE {mine} AND id IN (%s)" % ",".join(map(str, es or [0])))}
               for k, es in (("gameobject", gos), ("creature", crs))}
    near, spawns, service = {}, {}, {}
    for m in maps:
        near[m] = [(float(r["x"]), float(r["y"]), float(r["z"])) for r in ours(a.stack, " UNION ALL ".join(
            f"SELECT position_x x, position_y y, position_z z FROM {t} WHERE map = {m} AND {mine}" for t in ("creature", "gameobject")))]
        spawns[m] = list(near[m])
        service[m] = [(float(r["x"]), float(r["y"])) for r in ours(
            a.stack, "SELECT c.position_x x, c.position_y y FROM creature c JOIN creature_template t ON t.entry = c.id "
                     f"WHERE c.map = {m} AND c.{mine} AND (t.npcflag & {SERVICE_FLAGS}) <> 0")]
    poi = collections.defaultdict(list)
    for r in ours(a.stack, "SELECT i.MapID m, p.QuestID q, p.X x, p.Y y, p.Z z FROM quest_poi_points p JOIN quest_poi i "
                           f"ON i.QuestID = p.QuestID AND i.Idx1 = p.Idx1 WHERE p.Z <> 0 AND i.MapID IN ({a.maps})"):
        p = float(r["x"]), float(r["y"]), float(r["z"])
        poi[int(r["q"]), int(r["m"])].append(p)
        near[int(r["m"])].append(p)
    scout = load_scout()
    index = scout.load_uimap_index()
    nav = {m: NavHeight(m) for m in maps}

    def points_of(q, o, kind, ents):
        for m in maps:
            pts = []
            for e in ents:
                page = scout.read_cached(kind, e)
                pts += [(x, y) for pm, x, y, _ in scout.wowhead_points(scout.parse_mapper_data(page), index) if pm == m] if page else []
            if pts:
                return m, pts, "wowhead"
        for m in maps:
            if guide[q, o, m]:
                return m, guide[q, o, m], "guide"
        return None, [], "none"

    rows = {"gameobject": [], "creature": []}
    loot, chest_ids, templates, report = {}, set(), set(), []
    guid = {"gameobject": a.guid_base, "creature": a.guid_base}
    for (q, o, item), (kind, ents, title) in sorted(work.items()):
        need = amount[q, item] or 1
        if kind == "gameobject" and not objects:
            for e in ents:
                c = chest[e]
                lid = int(c["Data30"]) or int(c["Data1"])
                if not lid:
                    lid = e
                    chest_ids.add(e)
                loot[lid, item] = title
        ents_new = [e for e in ents if e not in spawned[kind]]
        m, pts, src = points_of(q, o, kind, ents)
        if len(ents_new) < len(ents) or not pts:
            report.append(f"{q}\t{title}\t{kind}\t{item}\t0\t{src}\t" + ("already spawned" if pts else "no point"))
            continue
        want = 1 if need == 1 else min(MAX_SOURCES, math.ceil(need * SPARE))
        kept, dropped = [], 0
        base = []
        for p in pts:
            if len(base) < MAX_SOURCES and all(math.dist(p, b) >= 4 for b in base):
                base.append(p)
        if want == 1 and src == "guide":
            base = base[:1]
        elif want == 1 and a.sources == "kills":   # one boss, where the guide sends the player
            at = guide[q, o, m][:1] or base[:1]
            base = [min(base, key=lambda p: math.dist(p, at[0]))]
        spots = list(places(base, want, RING_YD[kind]))
        stands = guide[q, o, m] if objects and 1 < need and len(guide[q, o, m]) < need else []
        for p in stands:   # a bot clicks an object once and looks for the next near the guide's point
            for ring in places([p], MAX_SOURCES, RING_YD[kind]):
                if sum(math.dist(p, s) <= GUIDE_YD for s in spots) > need:
                    break
                if all(math.dist(ring, s) >= 4 for s in spots):
                    spots.append(ring)
        for x, y in spots:
            if any(math.dist((x, y), k[:2]) < (4 if kind == "gameobject" else 14) for k in kept):
                continue
            if kind == "creature" and any(math.dist((x, y), n) < SERVICE_YD for n in service[m]):
                dropped += 1
                continue
            own = [p for p in poi[q, m] if math.dist(p[:2], (x, y)) <= POI_YD]
            limit = a.max_dz * (1 if kept or len(base) > 1 else 2)
            for known in (own, near[m], spawns[m]):
                hint = min(known, key=lambda n: math.dist(n[:2], (x, y)), default=None)
                z = nav[m].height(x, y, hint[2]) if hint else None
                if z is not None and abs(z - hint[2]) <= limit:
                    break
            else:
                dropped += 1
                continue
            kept.append((x, y, z))
        for n, (x, y, z) in enumerate(kept):
            e = ents_new[n % len(ents_new)]
            row = dict(guid=str(guid[kind]), id=str(e), map=str(m), spawnDifficulties="0", phaseUseFlags="0", PhaseId="0",
                       PhaseGroup="0", terrainSwapMap="-1", position_x=f"{x:.2f}", position_y=f"{y:.2f}", position_z=f"{z:.2f}")
            if kind == "gameobject":
                row.update(orientation="0", rotation0="0", rotation1="0", rotation2="0", rotation3="1", spawntimesecs="60",
                           animprogress="255", state="1")
            else:
                row.update(orientation="%.2f" % (guid[kind] % 63 / 10), spawntimesecs="120",
                           wander_distance="0" if want == 1 else "5", MovementType="0" if want == 1 else "1")
                templates.add(e)
            rows[kind].append(row)
            guid[kind] += 1
            if guid[kind] > a.guid_last:
                sys.exit("guid range overflow")
        spawned[kind].update(ents_new[:len(kept)])
        report.append(f"{q}\t{title}\t{kind}\t{item}\t{len(kept)}\t{src}\tneeds {need}, {len(base)} point(s), {dropped} dropped")

    if a.sources == "kills":
        out = ["-- Kill targets of the Midnight zone guides that had no spawn, at the map points of Wowhead and the guides, z from the",
               "-- navmesh. Generated by contrib/bots/gen_guide_point_quest_sources.py --sources kills.", ""]
    elif objects:
        out = ["-- Clickable quest objects of the Midnight zone guides, at the map points of Wowhead and the guides, z from the navmesh.",
               "-- Generated by contrib/bots/gen_guide_point_quest_sources.py --sources objects.", ""]
    else:
        out = ["-- Quest item sources of the Midnight zone guides: chests with their loot rows and item-dropping creatures, at the map",
               "-- points of Wowhead and the guides, z from the navmesh.",
               "-- Generated by contrib/bots/gen_guide_point_quest_sources.py.", ""]
        if chest_ids:
            out.append("UPDATE `gameobject_template` SET `Data1` = `entry` WHERE `entry` IN (%s);" % ", ".join(map(str, sorted(chest_ids))))
        out.append("DELETE FROM `gameobject_loot_template` WHERE (`Entry`, `ItemType`, `Item`) IN (%s);"
                   % ", ".join(f"({e}, 0, {i})" for e, i in sorted(loot)))
        out.append(insert("gameobject_loot_template", [dict(Entry=str(e), ItemType="0", Item=str(i), Chance="100", QuestRequired="1", LootMode="1",
                                                            GroupId="0", MinCount="1", MaxCount="1") for e, i in sorted(loot)],
                          ["Entry", "ItemType", "Item", "Chance", "QuestRequired", "LootMode", "GroupId", "MinCount", "MaxCount"]))
    for kind in {"items": ("gameobject", "creature"), "objects": ("gameobject",), "kills": ("creature",)}[a.sources]:
        out.append(f"DELETE FROM `{kind}` WHERE `guid` BETWEEN {a.guid_base} AND {a.guid_last};")
        if rows[kind]:
            out.append(insert(kind, rows[kind], list(rows[kind][0])))
    # The template rows have owners (creature_faction_zero, lw_quest_item_creature_loot); their statements go into those files.
    ids = ", ".join(map(str, sorted(templates)))
    tpl_sql = [f"UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN ({ids}) AND `faction` = 35;",
               f"UPDATE `creature_template_difficulty` SET `ContentTuningID` = {ZONE_TUNING} WHERE `Entry` IN ({ids}) "
               "AND `DifficultyID` = 0 AND `ContentTuningID` = 0;"]
    Path(a.out).write_text("\n".join(out) + "\n")
    if not objects:
        Path(a.templates_out).write_text("\n".join(tpl_sql) + "\n")
    Path(a.report).write_text("quest\ttitle\tkind\titem\tspawns\tpoints\tdetail\n" + "\n".join(report) + "\n")


if __name__ == "__main__":
    main()
