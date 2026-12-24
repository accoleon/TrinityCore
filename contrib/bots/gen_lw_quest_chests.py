#!/usr/bin/env python3
"""Generate the world (+ hotfixes) migration that ports LoreWalker's quest chests.

A quest chest is a gameobject_template of type 3 (chest) named by gameobject_questitem. The core drops
its quest item from gameobject_loot_template[Data1]; without a Data1, loot rows and spawns the bot's
guide step ends in `no_drop_source`. For every such chest that LoreWalker spawns on the map, this ports:
  - gameobject_template.Data1 (only when ours is 0) and Data2 (chestRestockTime),
  - the gameobject_loot_template rows of the loot id,
  - the gameobject spawns (our guids from GUID_BASE), phase 0 unless the reference (PhaseId, PhaseGroup)
    pair is one of our own spawns on the map; state and rotation from LoreWalker, spawntimesecs too up to MAX_RESPAWN.
An ItemSparse-less loot item gets an item_sparse hotfix clone (quest item flags of a sibling prototype).

Skipped, with the reason in the report: an entry we already spawn (any map) or whose questitem is already in
one of our gameobject_loot_template rows; a loot row that references another table or is not a plain item
(ItemType <> 0); a loot id of ours that already has rows; a missing Item.db2 row (no clone possible).
A chest whose item also drops from a creature is ported and noted `creature-drop`.
LoreWalker spawns of one entry within DUP_YD of each other are one spawn: the one with the shorter respawn is
ported (the first by guid on a tie); the dropped spawn's guid stays unused, so every other guid is unchanged.

--entry-loot also ports a chest whose LoreWalker template has no loot id: its loot id is then its own entry, its rows
are LoreWalker's rows under the entry (one guaranteed quest-only row per gameobject_questitem item when there are
none), and Data2 stays ours. --nav corrects a spawn's z that is off the map's navmesh (nav_height.py); a spawn with no navmesh near its height (a
seabed, a tree top) is dropped, or keeps LoreWalker's z with --keep-off-mesh. --entries ports only those chests, and ports
the spawns of a chest whose item one of our loot rows already has; an entry without a gameobject_questitem row takes the
items of its LoreWalker loot (--lw-dir).

SPAWN_Z corrects LoreWalker spawns, keyed by LoreWalker guid: a number is the spawn's z (x, y and orientation stay
LoreWalker's), None drops the spawn. It applies to the spawns written, after the duplicate choice, so a dropped spawn's
duplicate stays dropped and its guid stays unused.

The generator's own output (its guid range, the loot ids of the entries spawned there, its item_sparse clones)
is not counted as ours, so a rerun on a database that already applied its migrations writes the same files.

Another map or region needs its own guid range (--guid-base/--guid-last) and hotfix id range (--hotfix-base), so its
DELETE never touches another run's spawns. --box xmin,xmax,ymin,ymax limits the LoreWalker spawns to a region of the
map. --lw-dir reads LoreWalker from exported `mysql -B` files (lw_gameobject_template_type3.tsv or lw_gameobject_template.tsv,
lw_gameobject_<anything>.tsv spawns named by --lw-spawns, lw_gameobject_loot_template.tsv) instead of the docker
database.

Usage:
  gen_lw_quest_chests.py --stack i1516 --map 2444 --out WORLD.sql --hotfix-out HOTFIXES.sql [--report FILE.tsv]
      [--guid-base N --guid-last N --hotfix-base N --box X0,X1,Y0,Y1 --lw-dir DIR --lw-spawns FILE --entry-loot --nav
      --keep-off-mesh --entries E1,E2,...]
"""
import argparse
import subprocess
import sys
from pathlib import Path

from wowroot import REPO  # noqa: E402
GUID_BASE = 99472000
GUID_LAST = 99472999
HOTFIX_BASE = 1516001
HOTFIX_SPAN = 1000
sys.path.insert(0, str(REPO / "dev-tools/wowdb2"))
from wowdb2.db2 import open_table  # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gen_lw_objective_gameobjects import parse_file  # noqa: E402
from nav_height import NavHeight  # noqa: E402

SPARSE_HASH = open_table("ItemSparse").header["table_hash"]
PROTO_ITEM = 265695
SPARSE_BUILD = 69497
DUP_YD = 3.0
# LoreWalker guid -> z of the spawn, or None: the spawn is not ported.
SPAWN_Z = {"990000000101167623": None, "990000000101168176": "98.698",
           # below the floor of the building the chest stands in
           "990000000101165625": None, "990000000101166584": None}


MAX_RESPAWN = 300   # seconds; a quest chest that stays away longer stops the next player on the quest


def unesc(v):
    if v == "NULL":
        return None
    return v.replace("\\t", "\t").replace("\\n", "\n").replace("\\\\", "\\")


def parse(out):
    lines = [l for l in out.splitlines() if l and not l.startswith("mysql: [Warning]")]
    if not lines:
        return []
    head = lines[0].split("\t")
    return [dict(zip(head, map(unesc, l.split("\t")))) for l in lines[1:]]


def lw(sql):
    out = subprocess.run(
        ["docker", "exec", "lw1215-mysql", "sh", "-c",
         'mysql -uroot -p"$MYSQL_ROOT_PASSWORD" world -B -e "$0"', sql],
        check=True, capture_output=True, text=True, errors="replace").stdout
    return parse(out)


def ours(stack, sql, db="world"):
    out = subprocess.run([str(REPO / "tools/observe/observe"), stack, "db", "--database", db, sql],
                         check=True, capture_output=True, text=True, errors="replace").stdout
    return parse(out)


def has_row(table, item):
    return subprocess.run([str(REPO / "dev-tools/wowdb2/bin/wowdb2"), "get", table, "--id", str(item)],
                          capture_output=True, text=True).returncode == 0


def lit(v):
    if v is None:
        return "NULL"
    try:
        float(v)
        return v
    except ValueError:
        return "'" + v.replace("\\", "\\\\").replace("'", "''") + "'"


def insert(table, rows, cols):
    head = "INSERT INTO `%s` (%s) VALUES\n" % (table, ", ".join("`%s`" % c for c in cols))
    return head + ",\n".join("(" + ", ".join(lit(r[c]) for c in cols) + ")" for r in rows) + ";"


def dups(spawns):
    """The LoreWalker guids kept of one entry's spawns: shortest respawn first, then by guid, a spawn within DUP_YD of
    a kept one is dropped."""
    kept = []
    for s in sorted(spawns, key=lambda r: (int(r["spawntimesecs"]), int(r["guid"]))):
        p = [float(s[k]) for k in ("position_x", "position_y", "position_z")]
        if any(sum((p[i] - q[i]) ** 2 for i in range(3)) <= DUP_YD ** 2 for _, q in kept):
            continue
        kept.append((s["guid"], p))
    return {g for g, _ in kept}


def quest_item_name(stack, item):
    """The Display name of the quest objective (Type 1) that names the item, else `Item <id>`."""
    r = ours(stack, f"SELECT Description FROM quest_objectives WHERE Type = 1 AND ObjectID = {item} AND Description <> '' LIMIT 1")
    return r[0]["Description"] if r else f"Item {item}"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--map", type=int, required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--hotfix-out", required=True)
    ap.add_argument("--report")
    ap.add_argument("--guid-base", type=int, default=GUID_BASE)
    ap.add_argument("--guid-last", type=int, default=GUID_LAST)
    ap.add_argument("--hotfix-base", type=int, default=HOTFIX_BASE)
    ap.add_argument("--box", help="xmin,xmax,ymin,ymax: only LoreWalker spawns inside are ported")
    ap.add_argument("--lw-dir", help="directory of exported LoreWalker TSVs (read instead of the docker database)")
    ap.add_argument("--lw-spawns", default="lw_gameobject_map0_quelthalas.tsv", help="spawn TSV inside --lw-dir")
    ap.add_argument("--entry-loot", action="store_true", help="a chest without a loot id loots under its own entry")
    ap.add_argument("--nav", action="store_true", help="correct a spawn z that is off the map's navmesh")
    ap.add_argument("--keep-off-mesh", action="store_true",
                    help="with --nav: a spawn with no navmesh near its height keeps LoreWalker's z instead of being dropped")
    ap.add_argument("--entries", help="comma-separated gameobject entries: only these are ported")
    a = ap.parse_args()
    only = set(a.entries.split(",")) if a.entries else None
    nav = NavHeight(a.map) if a.nav else None
    guid_base, guid_last, hotfix_base = a.guid_base, a.guid_last, a.hotfix_base
    box = [float(v) for v in a.box.split(",")] if a.box else None

    ctpl = {r["entry"]: r for r in ours(a.stack, "SELECT entry, name, Data1, Data2 FROM gameobject_template WHERE type = 3")}
    qitems = {}
    for r in ours(a.stack, "SELECT GameObjectEntry, ItemId FROM gameobject_questitem ORDER BY GameObjectEntry, Idx"):
        if r["GameObjectEntry"] in ctpl:
            qitems.setdefault(r["GameObjectEntry"], []).append(r["ItemId"])
    own_range = f"guid BETWEEN {guid_base} AND {guid_last}"
    spawned = {r["id"] for r in ours(a.stack, f"SELECT DISTINCT id FROM gameobject WHERE NOT ({own_range})")}
    own_loot = (f"SELECT t.Data1 FROM gameobject_template t JOIN gameobject g ON g.id = t.entry "
                f"WHERE g.{own_range} AND t.Data1 <> 0")
    looted = {r["Item"] for r in ours(a.stack, "SELECT DISTINCT Item FROM gameobject_loot_template WHERE ItemType = 0 "
                                                f"AND Entry NOT IN ({own_loot})")}
    loot_ids = {r["Entry"] for r in ours(a.stack, f"SELECT DISTINCT Entry FROM gameobject_loot_template WHERE Entry NOT IN ({own_loot})")}
    creature_drop = {r["Item"] for r in ours(a.stack, "SELECT DISTINCT Item FROM creature_loot_template WHERE ItemType = 0")}
    our_phases = {(r["PhaseId"], r["PhaseGroup"]) for r in ours(
        a.stack, f"SELECT DISTINCT PhaseId, PhaseGroup FROM gameobject WHERE map = {a.map} UNION "
                 f"SELECT DISTINCT PhaseId, PhaseGroup FROM creature WHERE map = {a.map}")}
    hf_sparse = {r["ID"] for r in ours(a.stack, "SELECT ID FROM item_sparse WHERE ID NOT IN (SELECT RecordId FROM hotfix_data "
                                                f"WHERE Id BETWEEN {hotfix_base} AND {hotfix_base + HOTFIX_SPAN - 1} AND TableHash = {SPARSE_HASH})",
                                       "hotfixes")}

    if a.lw_dir:
        d = Path(a.lw_dir)
        tpl_file = d / "lw_gameobject_template_type3.tsv"
        lw_tpl = {r["entry"]: r for r in parse_file(tpl_file if tpl_file.exists() else d / "lw_gameobject_template.tsv")}
        lw_all = [r for r in parse_file(d / a.lw_spawns) if r["map"] == str(a.map)]
        lw_loot = {}
        for r in parse_file(d / "lw_gameobject_loot_template.tsv"):
            lw_loot.setdefault(r["Entry"], []).append(r)
    else:
        lw_tpl = {r["entry"]: r for r in lw("SELECT entry, name, Data1, Data2 FROM gameobject_template WHERE type = 3")}
        lw_all = lw(f"SELECT * FROM gameobject WHERE map = {a.map}")
        lw_loot = None
    lw_sp = {}
    for r in sorted(lw_all, key=lambda r: int(r["guid"])):
        if box and not (box[0] <= float(r["position_x"]) <= box[1] and box[2] <= float(r["position_y"]) <= box[3]):
            continue
        lw_sp.setdefault(r["id"], []).append(r)

    if only and lw_loot is not None:
        for entry in only & set(ctpl) - set(qitems):
            items = [r["Item"] for r in lw_loot.get(lw_tpl.get(entry, {}).get("Data1"), []) if r["ItemType"] == "0"]
            if items:
                qitems[entry] = items

    report, final = [], []
    for entry in sorted(qitems, key=int):
        if entry not in lw_sp or (only and entry not in only):
            continue  # not a chest LoreWalker spawns on this map
        items = qitems[entry]
        tag = f"{entry}\t{','.join(items)}"
        lt = lw_tpl.get(entry)
        if entry in spawned:
            report.append(f"skip\t{tag}\twe already spawn the entry")
            continue
        if only and any(i in looted for i in items):
            final.append((entry, items, None, lt or dict(name=ctpl[entry]["name"], Data2=ctpl[entry]["Data2"]), [], []))
            continue
        if any(i in looted for i in items):
            report.append(f"skip\t{tag}\tour gameobject_loot_template already loots the item")
            continue
        entry_loot = a.entry_loot and lt is not None and lt["Data1"] == "0"
        if entry_loot:
            lt = dict(lt, Data1=entry, Data2=ctpl[entry]["Data2"])
        if lt is None or lt["Data1"] == "0":
            report.append(f"skip\t{tag}\tLoreWalker template has no loot id")
            continue
        loot_id = ctpl[entry]["Data1"] if ctpl[entry]["Data1"] != "0" else lt["Data1"]
        if loot_id in loot_ids:
            report.append(f"skip\t{tag}\tour loot id {loot_id} already has rows")
            continue
        rows = (lw_loot.get(lt["Data1"], []) if lw_loot is not None
                else lw(f"SELECT * FROM gameobject_loot_template WHERE Entry = {lt['Data1']}"))
        if not rows and entry_loot:
            rows = [dict(Entry=entry, ItemType="0", Item=i, Chance="100", QuestRequired="1", LootMode="1", GroupId="0",
                         MinCount="1", MaxCount="1", Comment=None) for i in items]
        if not rows:
            report.append(f"skip\t{tag}\tLoreWalker loot id {lt['Data1']} has no rows")
            continue
        if any(r["ItemType"] != "0" for r in rows):
            report.append(f"skip\t{tag}\tloot references another table or is not a plain item")
            continue
        missing = []
        bad = None
        for r in rows:
            i = r["Item"]
            if i in hf_sparse or has_row("ItemSparse", i):
                continue
            if not has_row("Item", i):
                bad = i
                break
            missing.append(i)
        if bad:
            report.append(f"skip\t{tag}\titem {bad} has no Item.db2 row (no ItemSparse clone possible)")
            continue
        final.append((entry, items, loot_id, lt, rows, missing))

    out_sp, out_loot, out_tpl, sparse = [], [], [], []
    dropped = 0
    seen_sparse = set()
    guid = guid_base
    for entry, items, loot_id, lt, rows, missing in final:
        note = []
        for r in rows:
            if r["Item"] in creature_drop:
                note.append("creature-drop")
                break
        for i in missing:
            if i not in seen_sparse:
                seen_sparse.add(i)
                sparse.append(i)
        name = lt["name"]
        if loot_id is not None:
            out_tpl.append((entry, loot_id, lt["Data2"]))
        else:
            note.append("spawns only: our loot rows have the item")
        for r in rows:
            r2 = dict(r)
            r2["Entry"] = loot_id
            out_loot.append(r2)
        nph = 0
        kept = dups(lw_sp[entry])
        ndup = len(lw_sp[entry]) - len(kept)
        ndrop = sum(1 for g in kept if g in SPAWN_Z and SPAWN_Z[g] is None)
        dropped += ndup
        for s in lw_sp[entry]:
            if guid > guid_last:
                sys.exit("guid range overflow")
            z = SPAWN_Z.get(s["guid"], s["position_z"])
            if s["guid"] not in kept or z is None:
                guid += 1
                continue
            if nav and s["guid"] not in SPAWN_Z:
                z, why = nav.ground(s["position_x"], s["position_y"], z)
                if why:
                    note.append(f"guid {guid} {why}")
                if z is None and a.keep_off_mesh:
                    z = s["position_z"]
                    note[-1] = note[-1].replace("dropped", "kept")
                if z is None:
                    guid += 1
                    ndrop += 1
                    continue
            pid, pg = s["PhaseId"], s["PhaseGroup"]
            if (pid, pg) not in our_phases:
                pid, pg = "0", "0"
                nph += 1
            out_sp.append(dict(guid=str(guid), id=entry, map=str(a.map), zoneId="0", areaId="0",
                               spawnDifficulties=s["spawnDifficulties"].strip(), phaseUseFlags=s["phaseUseFlags"],
                               PhaseId=pid, PhaseGroup=pg, terrainSwapMap=s["terrainSwapMap"],
                               position_x=s["position_x"], position_y=s["position_y"], position_z=z,
                               orientation=s["orientation"], rotation0=s["rotation0"], rotation1=s["rotation1"],
                               rotation2=s["rotation2"], rotation3=s["rotation3"],
                               spawntimesecs=str(min(int(s["spawntimesecs"]), MAX_RESPAWN)), animprogress=s["animprogress"], state=s["state"],
                               ScriptName="", StringId=None, VerifiedBuild="0"))
            guid += 1
        if nph:
            note.append(f"{nph} spawns to phase 0")
        if ndup:
            note.append(f"{ndup} duplicate spawns within {DUP_YD:g} yd dropped")
        if missing:
            note.append("item_sparse clone " + ",".join(missing))
        if ndrop:
            note.append(f"{ndrop} spawns dropped by SPAWN_Z or the navmesh")
        report.append(f"add\t{entry}\t{','.join(items)}\t{name}: loot {loot_id}, {len(kept) - ndrop} spawns, "
                      f"{len(rows)} loot rows, Data2 {lt['Data2']}" + (" (" + "; ".join(note) + ")" if note else ""))

    out = ["-- Quest chests ported from LoreWalker: template loot id and restock time, gameobject_loot_template rows and",
           "-- spawns. Generated by contrib/bots/gen_lw_quest_chests.py.", ""]
    ids = ", ".join(e for e, _, _ in out_tpl) or "0"
    for entry, loot_id, d2 in out_tpl:
        out.append(f"UPDATE `gameobject_template` SET `Data1` = {loot_id}, `Data2` = {d2} WHERE `entry` = {entry};")
    lids = ", ".join(sorted({r["Entry"] for r in out_loot}, key=int)) or "0"
    out.append(f"DELETE FROM `gameobject_loot_template` WHERE `Entry` IN ({lids});")
    if out_loot:
        out.append(insert("gameobject_loot_template", out_loot, list(out_loot[0].keys())))
    out.append(f"DELETE FROM `gameobject` WHERE `guid` BETWEEN {guid_base} AND {guid_last};")
    if out_sp:
        out.append(insert("gameobject", out_sp, list(out_sp[0].keys())))
    Path(a.out).write_text("\n".join(out) + "\n")

    hf = ["-- item_sparse clones for quest chest loot items that have an Item.db2 row but no ItemSparse row.",
          "-- Generated by contrib/bots/gen_lw_quest_chests.py.", ""]
    if sparse:
        names = {i: quest_item_name(a.stack, i) for i in sparse}
        hid = hotfix_base
        hf.append(f"DELETE FROM `item_sparse` WHERE `ID` IN ({', '.join(sparse)});")
        for i in sparse:
            nm = names[i]
            hf.append("DROP TEMPORARY TABLE IF EXISTS `tmp_item_sparse_proto`;")
            hf.append(f"CREATE TEMPORARY TABLE `tmp_item_sparse_proto` AS SELECT * FROM `item_sparse` WHERE `ID` = {PROTO_ITEM};")
            hf.append(f"UPDATE `tmp_item_sparse_proto` SET `ID` = {i}, `Display` = {lit(nm)}, `Description` = '', "
                      f"`Stackable` = 20, `MaxCount` = 20, `Flags1` = 67648, `Flags2` = 8192, `Bonding` = 4, "
                      f"`OverallQualityID` = 1, `ExpansionID` = 9, `VerifiedBuild` = {SPARSE_BUILD};")
            hf.append("INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;")
            hf.append("DROP TEMPORARY TABLE `tmp_item_sparse_proto`;")
        hf.append(f"DELETE FROM `hotfix_data` WHERE `Id` BETWEEN {hotfix_base} AND {hotfix_base + HOTFIX_SPAN - 1};")
        hf.append("INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES")
        hf.append(",\n".join(f"({hotfix_base + k}, {hotfix_base + k}, {SPARSE_HASH}, {i}, 1, {SPARSE_BUILD})"
                             for k, i in enumerate(sparse)) + ";")
    Path(a.hotfix_out).write_text("\n".join(hf) + "\n")
    if a.report:
        Path(a.report).write_text("\n".join(report) + "\n")
    skips = {}
    for l in report:
        if l.startswith("skip"):
            k = l.split("\t")[3]
            skips[k] = skips.get(k, 0) + 1
    print(f"ported {len(final)} chests, {len(out_sp)} spawns, {len(out_loot)} loot rows, {len(sparse)} item_sparse clones; "
          f"skipped {sum(skips.values())}; {dropped} duplicate spawns dropped", file=sys.stderr)
    for k, v in sorted(skips.items()):
        print(f"  {v}\t{k}", file=sys.stderr)


if __name__ == "__main__":
    main()
