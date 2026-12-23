#!/usr/bin/env python3
"""Generate the world migration that spawns a server areatrigger for every
QUEST_OBJECTIVE_AREA_TRIGGER_ENTER (type 19) objective of a quest on the
Zygor guide of one expansion (--expansion) that has no spawned areatrigger.

The objective is credited only by AreaTrigger::HandleUnitEnter of a spawned
areatrigger whose AreaTriggerId is the objective's ObjectID, so each one gets:
  - areatrigger_template (Id = ObjectID, IsCustom 0) when missing,
  - a custom areatrigger_create_properties row (sphere, radius RADIUS),
  - an areatrigger spawn at every distinct point of a guide row that names the
    objective (bot_guide_step quest_id + objective_index, the index counted over
    the quest's non-hidden objectives in `Order`, StorageIndex order, the way
    GetGuideQuestObjective walks Quest::GetObjectives()).

Ground z: the guide carries x/y only. The walkable navmesh surfaces at x/y are
read from data/mmaps (dev-tools/nav-links). With the z of the objective's
quest_poi_points point closest to x/y (within 80 yd; else any POI point of the
quest within 160 yd) the spawn takes, in order: the surface at x/y nearest that
z within 15 yd - the POI z is the floor of a cave, not the terrain above it -;
the same over points 2 yd around x/y, where x/y falls in a hole of the mesh; the
highest surface at x/y under that z. The POI z itself is never the spawn z: the
sphere is a 3D range (AreaTrigger::SearchUnitInSphere), so a centre more than
its radius above the floor is out of reach of a unit on it. A row with no
surface under the POI z is skipped and listed. Without a POI z a single surface
is taken; several surfaces or none is skipped. A guide point on a map the
objective's POI points are not on is skipped as a misplaced guide point.

The template ids the existing --out file already inserts are kept: the DB the
generator reads may already hold the rows that file created.

Usage:
  gen_quest_areatrigger_spawns.py --stack i1503 --out FILE.sql [--report FILE.tsv]
      [--expansion dragonflight|the-war-within|midnight]

Each expansion owns an id range. An objective already spawned outside the
expansion's own range counts as spawned, except that an expansion ignores the
ranges of the later ones so its output does not depend on them. The spawn counts
whether its template is custom or not: HandleUnitEnter credits by the template
id alone, so a scripted custom areatrigger with the objective's id credits it.
"""
import argparse
import math
import subprocess
import sys
from pathlib import Path

from wowroot import REPO  # noqa: E402

EXPANSIONS = {
    # name: (guide name fragment, first id, last id, header label, ranges ignored when counting spawns)
    "dragonflight": ("Dragonflight", 99450301, 99450399, "Dragonflight", [(99450400, 99450999), (99461001, 99461999)]),
    "the-war-within": ("The War Within", 99450400, 99450999, "The War Within", [(99461001, 99461999)]),
    "midnight": ("Midnight (80-90)", 99461001, 99461999, "Midnight", []),
}
RADIUS = 10.0
SAME_POINT = 10.0           # guide points of one objective closer than this share a spawn
POI_MAX_DIST = 80.0         # a POI point farther than this from the guide point gives no z
POI_MESH_DIST = 15.0        # a mesh surface within this of the POI z is the floor the POI marks
HOLE_RING = 2.0             # sample distance around x/y when x/y falls in a hole of the mesh

GUIDE_FILTER = ""
ID_BASE = ID_LAST = 0


def query(stack, sql, database=None):
    cmd = [str(REPO / "tools/observe/observe"), stack, "db"]
    if database:
        cmd += ["--database", database]
    out = subprocess.run(cmd + [sql], check=True, capture_output=True, text=True).stdout
    lines = [l for l in out.splitlines() if l and not l.startswith("mysql: [Warning]")]
    if not lines:
        return []
    head = lines[0].split("\t")
    rows = []
    for l in lines[1:]:
        vals = [None if v == "NULL" else v for v in l.split("\t")]
        rows.append(dict(zip(head, vals)))
    return rows


def mesh_heights(meshes, mmaps, map_id, x, y):
    sys.path.insert(0, str(REPO / "dev-tools/nav-links"))
    from navlinks import mesh as M
    if map_id not in meshes:
        try:
            meshes[map_id] = M.MapMesh(mmaps, map_id)
        except Exception:
            meshes[map_id] = None
    mm = meshes[map_id]
    if mm is None:
        return []
    recast = M.world_to_recast((x, y, 0.0))
    heights = []
    for ref in mm.tiles_for_point(recast):
        tile = mm.tile(ref.x, ref.y)
        if tile is None:
            continue
        for poly_verts, _n, _a, ptype in tile.polys:
            if ptype != 0 or len(poly_verts) < 3:
                continue
            pts = [tile.verts[i] for i in poly_verts]
            if not M._point_in_poly(recast[0], recast[2], pts):
                continue
            h = M._surface_height(recast[0], recast[2], pts)
            if h is None:
                h = sum(p[1] for p in pts) / len(pts)
            heights.append(h)   # recast y is world z
    # merge surfaces within 2 yd (adjacent detail polys)
    heights.sort()
    merged = []
    for h in heights:
        if not merged or h - merged[-1] > 2.0:
            merged.append(h)
    return merged


def ring_heights(meshes, mmaps, map_id, x, y):
    hs = []
    for k in range(8):
        a = k * math.pi / 4
        hs += mesh_heights(meshes, mmaps, map_id, x + HOLE_RING * math.cos(a), y + HOLE_RING * math.sin(a))
    return sorted(hs)


def nearest_z(points, m, x, y, limit):
    best, z = None, None
    for p in points:
        if int(p["MapID"]) != m:
            continue
        d = math.hypot(float(p["X"]) - x, float(p["Y"]) - y)
        if d <= limit and (best is None or d < best):
            best, z = d, float(p["Z"])
    return z


def sql_str(s):
    return "'" + s.replace("\\", "\\\\").replace("'", "''") + "'"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report")
    ap.add_argument("--mmaps", default=str(REPO / "data/mmaps"))
    ap.add_argument("--expansion", choices=sorted(EXPANSIONS), default="dragonflight")
    a = ap.parse_args()
    global GUIDE_FILTER, ID_BASE, ID_LAST
    frag, ID_BASE, ID_LAST, label, ignored = EXPANSIONS[a.expansion]
    GUIDE_FILTER = f"g.source = 'zygor' AND g.guide LIKE '%{frag}%'"
    not_between = "".join(f" AND cp.Id NOT BETWEEN {lo} AND {hi}" for lo, hi in ignored)

    kept_templates = set()
    if Path(a.out).exists():
        for line in Path(a.out).read_text().splitlines():
            if line.startswith("DELETE FROM `areatrigger_template` WHERE `Id` IN ("):
                kept_templates = {int(t) for t in line.split("(", 1)[1].split(")", 1)[0].split(",")}

    objectives = query(a.stack, f"""
        SELECT qo.ID, qo.QuestID, qo.ObjectID, qo.Flags, qo.Description,
          (SELECT COUNT(*) FROM world.areatrigger_template t WHERE t.Id = qo.ObjectID AND t.IsCustom = 0) AS tmpl,
          (SELECT COUNT(*) FROM world.areatrigger s JOIN world.areatrigger_create_properties cp
              ON cp.Id = s.AreaTriggerCreatePropertiesId AND cp.IsCustom = s.IsCustom
            WHERE cp.AreaTriggerId = qo.ObjectID
              AND cp.Id NOT BETWEEN {ID_BASE} AND {ID_LAST}{not_between}) AS spawns,
          (SELECT GROUP_CONCAT(s.SpawnId ORDER BY s.SpawnId) FROM world.areatrigger s JOIN world.areatrigger_create_properties cp
              ON cp.Id = s.AreaTriggerCreatePropertiesId AND cp.IsCustom = s.IsCustom
            WHERE cp.AreaTriggerId = qo.ObjectID AND cp.IsAreatriggerCustom = 1) AS custom_spawns,
          (SELECT COUNT(*) FROM world.quest_objectives o2 WHERE o2.QuestID = qo.QuestID AND (o2.Flags & 8) = 0
              AND (o2.`Order` < qo.`Order` OR (o2.`Order` = qo.`Order` AND o2.StorageIndex < qo.StorageIndex))) + 1 AS guide_index,
          (SELECT LogTitle FROM world.quest_template q WHERE q.ID = qo.QuestID) AS title
        FROM world.quest_objectives qo
        WHERE qo.Type = 19 AND qo.QuestID IN (SELECT DISTINCT g.quest_id FROM bot_guide_step g WHERE {GUIDE_FILTER})
        ORDER BY qo.ObjectID, qo.QuestID, qo.ID""")

    report = []
    placed = {}      # ObjectID -> list of (x, y, z, map, comment)
    templates = set()
    meshes = {}
    for o in objectives:
        oid, qid, at = int(o["ID"]), int(o["QuestID"]), int(o["ObjectID"])
        tag = f"{qid}\t{oid}\t{at}"
        if int(o["Flags"]) & 8:
            report.append(f"skip\t{tag}\thidden objective: no guide row can name it")
            continue
        if int(o["spawns"]) > 0:
            custom = f" (custom template, spawn {o['custom_spawns']})" if o["custom_spawns"] else ""
            report.append(f"skip\t{tag}\talready spawned{custom}")
            continue
        gi = int(o["guide_index"])
        rows = query(a.stack, f"""SELECT g.id, g.map_id, g.world_x, g.world_y, g.action FROM bot_guide_step g
            WHERE {GUIDE_FILTER} AND g.quest_id = {qid} AND g.objective_index = {gi}
              AND g.world_x IS NOT NULL AND g.map_id IS NOT NULL ORDER BY g.id""")
        if not rows:
            report.append(f"skip\t{tag}\tno guide row names objective index {gi}")
            continue
        poi = query(a.stack, f"""SELECT p.MapID, pp.X, pp.Y, pp.Z FROM quest_poi p
            JOIN quest_poi_points pp ON pp.QuestID = p.QuestID AND pp.Idx1 = p.Idx1
            WHERE p.QuestObjectiveID = {oid} AND pp.Z <> 0""", "world")
        qpoi = query(a.stack, f"""SELECT p.MapID, pp.X, pp.Y, pp.Z FROM quest_poi p
            JOIN quest_poi_points pp ON pp.QuestID = p.QuestID AND pp.Idx1 = p.Idx1
            WHERE p.QuestID = {qid} AND pp.Z <> 0""", "world")
        for r in rows:
            m, x, y = int(r["map_id"]), float(r["world_x"]), float(r["world_y"])
            if any(p[3] == m and math.hypot(p[0] - x, p[1] - y) < SAME_POINT for p in placed.get(at, [])):
                continue
            if poi and not any(int(p["MapID"]) == m for p in poi):
                report.append(f"skip\t{tag}\tguide row {r['id']} map {m} ({x:.1f},{y:.1f}): the objective's "
                              f"quest_poi points are on map(s) {sorted({int(p['MapID']) for p in poi})}, not this one")
                continue
            pz = nearest_z(poi, m, x, y, POI_MAX_DIST)
            src = "POI z"
            if pz is None:
                pz, src = nearest_z(qpoi, m, x, y, 2 * POI_MAX_DIST), "quest POI z"
            hs = mesh_heights(meshes, a.mmaps, m, x, y)
            z = None
            if pz is not None:
                near = [h for h in hs if abs(h - pz) <= POI_MESH_DIST]
                ring = [] if near else [h for h in ring_heights(meshes, a.mmaps, m, x, y)
                                        if abs(h - pz) <= POI_MESH_DIST]
                under = [h for h in hs if h <= pz]
                if near:
                    z = min(near, key=lambda h: abs(h - pz))
                    how = f"mesh surface nearest {src} {pz:.0f} ({len(hs)} surfaces)"
                elif ring:
                    z = min(ring, key=lambda h: abs(h - pz))
                    how = f"mesh surface {HOLE_RING:g} yd off x/y nearest {src} {pz:.0f} (x/y in a mesh hole)"
                elif under:
                    z = max(under)
                    how = f"highest mesh surface under {src} {pz:.0f}, none within {POI_MESH_DIST:g} ({len(hs)} surfaces)"
                else:
                    report.append(f"skip\t{tag}\tguide row {r['id']} map {m} ({x:.1f},{y:.1f}): {src} {pz:.0f}, "
                                  f"no mesh surface under it {[round(h) for h in hs]}")
                    continue
            elif hs and len(hs) == 1:
                z, how = hs[0], "single mesh surface, no POI z"
            else:
                report.append(f"skip\t{tag}\tguide row {r['id']} map {m} ({x:.1f},{y:.1f}): "
                              f"{len(hs)} mesh surfaces {[round(h) for h in hs]}, no POI z")
                continue
            comment = f"{o['title']} ({qid}) - {o['Description']} (guide row {r['id']})"
            placed.setdefault(at, []).append((x, y, z, m, comment))
            if int(o["tmpl"]) == 0 or at in kept_templates:
                templates.add(at)
            report.append(f"add\t{tag}\tguide row {r['id']} map {m} ({x:.1f},{y:.1f},{z:.1f}) {how}")

    n = sum(len(v) for v in placed.values())
    if ID_BASE + n - 1 > ID_LAST:
        sys.exit(f"{n} spawns overflow the id range {ID_BASE}-{ID_LAST}")

    out = [
        f"-- {label} Zygor guide quests: every QUEST_OBJECTIVE_AREA_TRIGGER_ENTER objective without a spawned",
        "-- server areatrigger gets one at the guide point that names it (sphere radius 10, z on the navmesh floor: the",
        "-- surface nearest the objective's quest_poi_points z, else the one under it). Generated by",
        "-- contrib/bots/gen_quest_areatrigger_spawns.py.",
        "",
        f"DELETE FROM `areatrigger` WHERE `SpawnId` BETWEEN {ID_BASE} AND {ID_LAST};",
        f"DELETE FROM `areatrigger_create_properties` WHERE `Id` BETWEEN {ID_BASE} AND {ID_LAST} AND `IsCustom` = 1;",
    ]
    if templates:
        ids = ",".join(str(t) for t in sorted(templates))
        out.append(f"DELETE FROM `areatrigger_template` WHERE `Id` IN ({ids}) AND `IsCustom` = 0;")
        out.append("INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES")
        out.append(",\n".join(f"({t}, 0, 0, 0, 0, 0)" for t in sorted(templates)) + ";")
    cp, sp = [], []
    i = ID_BASE
    for at in sorted(placed):
        for x, y, z, m, comment in placed[at]:
            # PhaseUseFlags 1 (always visible): a quest in progress may phase its area, and the trigger credits only a
            # player holding the objective.
            cp.append(f"({i}, 1, {at}, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 0, {RADIUS:g}, {RADIUS:g}, 0, 0, 0, 0, 0, 0, '', 0)")
            sp.append(f"({i}, {i}, 1, {m}, '0', {x:.2f}, {y:.2f}, {z:.2f}, 0, 1, 0, 0, '', {sql_str(comment)}, 0)")
            i += 1
    if cp:
        out.append("INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `ScriptName`, `VerifiedBuild`) VALUES")
        out.append(",\n".join(cp) + ";")
        out.append("INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES")
        out.append(",\n".join(sp) + ";")
    Path(a.out).write_text("\n".join(out) + "\n")
    rep = "\n".join(report) + "\n"
    if a.report:
        Path(a.report).write_text(rep)
    sys.stdout.write(rep)
    print(f"spawns {n}, objectives placed {len({l.split(chr(9))[2] for l in report if l.startswith('add')})}, "
          f"templates {len(templates)}, skipped {sum(1 for l in report if l.startswith('skip'))}", file=sys.stderr)


if __name__ == "__main__":
    main()
