#!/usr/bin/env python3
"""Generate the world (+ hotfixes) migration that ports LoreWalker's quest chests and quest-serving gameobjects
on a set of maps (default the Khaz Algar maps 2552 and 2601).

Input is an export of LoreWalker's rows (tab-separated, with a header) for the gameobjects LoreWalker spawns on
the maps: `lw_gameobject.tsv`, `lw_gameobject_template.tsv`, `lw_gameobject_addon.tsv`,
`lw_gameobject_template_addon.tsv`, `lw_gameobject_loot_template.tsv`, `lw_gameobject_questitem.tsv`,
`lw_smart_scripts_go.tsv`. Our side is read from a slice's databases.

Quest chest: a type-3 gameobject_template that gameobject_questitem (ours or LoreWalker's) names, or whose
LoreWalker loot rows include a QuestRequired row. The core drops its loot from gameobject_loot_template[Data1];
without a Data1, rows and spawns a guide step ends in `no_drop_source`. The loot id is our Data1, else
LoreWalker's Data1, else the entry itself when LoreWalker keys the rows by the entry. Ported:
  - gameobject_template.Data1 (only where ours is 0) and Data2 (chestRestockTime),
  - the gameobject_loot_template rows of the loot id,
  - the spawns,
  - an item_sparse hotfix clone for a loot item that has an Item.db2 row but no ItemSparse row.
Skipped, with the reason in the report: an entry we already spawn on the map; an item our
gameobject_loot_template already loots; a loot row that references another table or is not a plain item; a loot
id of ours that already has rows; an item with no Item.db2 row. A chest whose item also drops from a creature is
ported and noted.

Quest-serving gameobject: an entry LoreWalker spawns on the map, we do not, whose template of ours is of a type
a player uses (2 questgiver, 3 chest, 10 goober, 22 spellcaster) and quest content uses it, one of:
  - objective:     one of our quest_objectives of Type 2 names it;
  - questitem:     gameobject_questitem names it;
  - goober_quest:  a goober whose Data1 questID is one of our quests;
  - goober_credit: a goober whose Data10 spell has a QUEST_COMPLETE (16), SEND_EVENT (61), KILL_CREDIT (90)
                   or KILL_CREDIT2 (134) effect (SpellEffect.db2);
  - zygor:         a `click` line of the Zygor guides of the expansion names it, by `##id` or by name.
It ports the spawns, gameobject_addon of a ported spawn, a missing gameobject_template_addon (unless its flags
make the object unusable) and gameobject SmartAI when ours has neither. Template fields other than the chest
Data1/Data2 are never written. A chest skipped above is not ported as a plain object either.

Spawns (our guids from --guid-base, in entry then LoreWalker guid order): zoneId/areaId 0, spawnDifficulties '0';
PhaseId/PhaseGroup kept when the pair is one of our own map spawns' or the PhaseId is in our phase_area, else 0.
A row with a non-unit rotation quaternion is a column-shifted import and is dropped; a spawn within the
duplicate distance of one already ported for the entry, or of one of our map spawns carrying the same name, is
dropped.

The generator's own guid range, loot ids and item_sparse clones are not counted as ours, so a rerun on a
database that applied the migration writes the same files.

Usage:
  gen_lw_khaz_algar_quest_gameobjects.py --stack i1639 --lw-dir build/i1639 --out WORLD.sql --hotfix-out HOTFIXES.sql \
      [--report FILE.tsv] [--maps 2552,2601] [--guid-base 99530000 --guid-last 99539999] [--hotfix-base 1639001]
"""
import argparse
import collections
import glob
import math
import re
import subprocess
import sys
from pathlib import Path

REPO = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(REPO / "dev-tools/wowdb2"))
from wowdb2.db2 import open_table  # noqa: E402

CHEST_DUP_YD = 3.0
OBJECT_DUP_YD = 1.5
USED_TYPES = {"2", "3", "10", "22"}
CREDIT_EFFECTS = {16, 61, 90, 134}
BLOCKING_FLAGS = 0x1 | 0x2 | 0x4 | 0x10
IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
TREE = Path(__file__).resolve().parents[2]
ZYGOR = Path("/home/accoleon/wowmidnight-runtime/client-70961/_retail_/Interface/AddOns/ZygorGuidesViewer/Guides-Retail")
PROTO_ITEM = 265695
SPARSE_BUILD = 69497
SPAWN_COLS = ["guid", "id", "map", "zoneId", "areaId", "spawnDifficulties", "phaseUseFlags", "PhaseId", "PhaseGroup",
              "terrainSwapMap", "position_x", "position_y", "position_z", "orientation", "rotation0", "rotation1",
              "rotation2", "rotation3", "spawntimesecs", "animprogress", "state", "ScriptName", "StringId",
              "VerifiedBuild"]
SMART_TAIL = ["target_x", "target_y", "target_z", "target_o", "comment"]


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


def tsv(path):
    lines = Path(path).read_text(errors="replace").split("\n")
    head = lines[0].rstrip("\r").split("\t")
    if head and head[-1] == "":
        head = head[:-1] + SMART_TAIL
    return [dict(zip(head, map(unesc, l.rstrip("\r").split("\t")))) for l in lines[1:] if l]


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


def name_key(name):
    """A gameobject name compared the way the guide compiler compares a `click` line's name."""
    key = re.sub(r"[^a-z0-9 ]", "", (name or "").lower()).strip()
    key = re.sub(r"^the ", "", key)
    return " ".join(w[:-1] if len(w) > 3 and w.endswith("s") else w for w in key.split())


def zygor_clicks(root, tag):
    """(name keys, ids) of every `click` line of the leveling, dailies and achievement guides of one expansion."""
    names, ids = set(), set()
    for f in sorted(glob.glob(str(root / f"**/*{tag}*.lua"), recursive=True)):
        if "Trial" in f or not any(k in f for k in ("Leveling", "Dailies", "Achievements")):
            continue
        for line in open(f, errors="replace"):
            m = re.match(r"\s*click (.+)", line)
            if not m:
                continue
            for part in m.group(1).split("|")[0].split(","):
                mm = re.match(r"\s*(.*?)(?:##(\d+))?\+?\s*$", part)
                if mm:
                    names.add(name_key(mm.group(1).rstrip("+ ")))
                    if mm.group(2):
                        ids.add(mm.group(2))
    return names, ids


def well_formed(s, maps):
    try:
        q = sum(float(s["rotation%d" % i]) ** 2 for i in range(4))
        float(s["position_x"]), float(s["position_y"]), float(s["position_z"])
    except (TypeError, ValueError):
        return False
    return abs(q - 1.0) < 0.05 and str(s["map"]).strip() in maps


def dedupe(spawns, dist, maps):
    """The well-formed spawns of one entry, shortest respawn first then by guid, minus a spawn within `dist` of a kept one."""
    kept, bad, dup = [], 0, 0
    for s in sorted(spawns, key=lambda r: (int(r["spawntimesecs"]), int(r["guid"]))):
        if not well_formed(s, maps):
            bad += 1
            continue
        p = tuple(float(s[k]) for k in ("position_x", "position_y", "position_z"))
        if any(math.dist(p, q) <= dist for _, q in kept):
            dup += 1
            continue
        kept.append((s, p))
    return sorted(kept, key=lambda t: int(t[0]["guid"])), bad, dup


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--lw-dir", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--hotfix-out", required=True)
    ap.add_argument("--report")
    ap.add_argument("--maps", default="2552,2601")
    ap.add_argument("--guid-base", type=int, default=99530000)
    ap.add_argument("--guid-last", type=int, default=99539999)
    ap.add_argument("--hotfix-base", type=int, default=1639001)
    ap.add_argument("--zygor", default=str(ZYGOR))
    ap.add_argument("--zygor-tag", default="TWW")
    a = ap.parse_args()
    d = Path(a.lw_dir)
    maps = a.maps.split(",")
    base, last, hbase = a.guid_base, a.guid_last, a.hotfix_base
    sparse_hash = open_table("ItemSparse").header["table_hash"]

    lw_sp = collections.defaultdict(list)
    for r in tsv(d / "lw_gameobject.tsv"):
        if r["map"].strip() in maps:
            lw_sp[r["id"]].append(r)
    lw_tpl = {r["entry"]: r for r in tsv(d / "lw_gameobject_template.tsv")}
    lw_addon = {r["guid"]: r for r in tsv(d / "lw_gameobject_addon.tsv")}
    lw_tpl_addon = {r["entry"]: r for r in tsv(d / "lw_gameobject_template_addon.tsv")}
    lw_smart = collections.defaultdict(list)
    for r in tsv(d / "lw_smart_scripts_go.tsv"):
        if r["source_type"] == "1":
            lw_smart[r["entryorguid"]].append(r)
    lw_qitem = collections.defaultdict(list)
    for r in sorted(tsv(d / "lw_gameobject_questitem.tsv"), key=lambda r: (r["GameObjectEntry"], int(r["Idx"]))):
        lw_qitem[r["GameObjectEntry"]].append(r["ItemId"])
    lw_loot = collections.defaultdict(list)
    for r in tsv(d / "lw_gameobject_loot_template.tsv"):
        lw_loot[r["Entry"]].append(r)

    ids = ", ".join(sorted(lw_sp, key=int)) or "0"
    own = f"guid BETWEEN {base} AND {last}"
    mapin = ", ".join(maps)
    tpl_cols = [r["Field"] for r in ours(a.stack, "SHOW COLUMNS FROM gameobject_template")]
    data = [c for c in tpl_cols if re.fullmatch(r"Data\d+", c)]
    sel = ", ".join(["entry", "AIName", "ScriptName", "type", "displayId", "name", "castBarCaption", "size"] + data)
    our_tpl = {r["entry"]: r for r in ours(a.stack, f"SELECT {sel} FROM gameobject_template WHERE entry IN ({ids})")}

    qitems = collections.defaultdict(list)
    for r in ours(a.stack, f"SELECT GameObjectEntry, ItemId FROM gameobject_questitem WHERE GameObjectEntry IN ({ids}) "
                           "ORDER BY GameObjectEntry, Idx"):
        qitems[r["GameObjectEntry"]].append(r["ItemId"])
    for e, its in lw_qitem.items():
        for i in its:
            if i not in qitems[e]:
                qitems[e].append(i)
    our_obj = {r["ObjectID"] for r in ours(a.stack, f"SELECT DISTINCT ObjectID FROM quest_objectives WHERE Type = 2 "
                                                    f"AND ObjectID IN ({ids})")}
    quests = {r["ID"] for r in ours(a.stack, "SELECT ID FROM quest_template")}
    spawned = {r["id"] for r in ours(a.stack, f"SELECT DISTINCT id FROM gameobject WHERE map IN ({mapin}) "
                                              f"AND NOT ({own}) AND id IN ({ids})")}
    own_loot = (f"SELECT t.Data1 FROM gameobject_template t JOIN gameobject g ON g.id = t.entry "
                f"WHERE g.{own} AND t.Data1 <> 0")
    looted = {r["Item"] for r in ours(a.stack, "SELECT DISTINCT Item FROM gameobject_loot_template WHERE ItemType = 0 "
                                               f"AND Entry NOT IN ({own_loot})")}
    loot_ids = {r["Entry"] for r in ours(a.stack, f"SELECT DISTINCT Entry FROM gameobject_loot_template "
                                                  f"WHERE Entry NOT IN ({own_loot})")}
    creature_drop = {r["Item"] for r in ours(a.stack, "SELECT DISTINCT Item FROM creature_loot_template WHERE ItemType = 0")}
    our_phases = {(r["PhaseId"], r["PhaseGroup"]) for r in ours(
        a.stack, f"SELECT DISTINCT PhaseId, PhaseGroup FROM gameobject WHERE map IN ({mapin}) AND NOT ({own}) UNION "
                 f"SELECT DISTINCT PhaseId, PhaseGroup FROM creature WHERE map IN ({mapin})")}
    phase_area = {r["PhaseId"] for r in ours(a.stack, "SELECT DISTINCT PhaseId FROM phase_area")}
    hf_sparse = {r["ID"] for r in ours(
        a.stack, f"SELECT ID FROM item_sparse WHERE ID NOT IN (SELECT RecordId FROM hotfix_data WHERE Id BETWEEN {hbase} "
                 f"AND {hbase + 999} AND TableHash = {sparse_hash})", "hotfixes")}
    our_smart = {r["entryorguid"] for r in ours(
        a.stack, f"SELECT DISTINCT entryorguid FROM smart_scripts WHERE source_type = 1 AND entryorguid IN ({ids})")}
    our_tpl_addon = {r["entry"] for r in ours(a.stack, f"SELECT entry FROM gameobject_template_addon WHERE entry IN ({ids})")}
    named = collections.defaultdict(list)
    for r in ours(a.stack, f"SELECT t.name, g.position_x, g.position_y, g.position_z FROM gameobject g JOIN "
                           f"gameobject_template t ON t.entry = g.id WHERE g.map IN ({mapin}) AND NOT (g.{own})"):
        named[name_key(r["name"])].append((float(r["position_x"]), float(r["position_y"]), float(r["position_z"])))
    effects = collections.defaultdict(set)
    for r in open_table("SpellEffect").records:
        effects[r["SpellID"]].add(r["Effect"])
    z_names, z_ids = zygor_clicks(Path(a.zygor), a.zygor_tag)

    def phase_of(s):
        pid, pg = (s["PhaseId"] or "0").strip(), (s["PhaseGroup"] or "0").strip()
        if (pid, pg) != ("0", "0") and (pid, pg) not in our_phases and not (pg == "0" and pid in phase_area):
            return "0", "0", True
        return pid, pg, False

    report, counts = [], collections.Counter()
    chest_final = []
    chest_seen = set()

    # ---- chests ----
    for entry in sorted(lw_sp, key=int):
        ot, lt = our_tpl.get(entry), lw_tpl.get(entry)
        if ot is None or ot["type"] != "3" or lt is None:
            continue
        lw_loot_id = lt["Data1"] if lt["Data1"] not in (None, "0") else entry
        rows = lw_loot.get(lw_loot_id, [])
        items = qitems.get(entry, [])
        if not items and not any(r["QuestRequired"] == "1" for r in rows):
            continue
        chest_seen.add(entry)
        tag = f"{entry}\t{ot['name']}"
        if entry in spawned:
            report.append(f"skip\t{tag}\twe already spawn the entry on the map")
            counts["skip: already on the map"] += 1
            continue
        loot_id = ot["Data1"] if ot["Data1"] != "0" else lw_loot_id
        why = None
        if not rows:
            why = f"LoreWalker loot id {lw_loot_id} has no rows"
        elif loot_id in loot_ids:
            why = f"our loot id {loot_id} already has rows"
        elif any(r["ItemType"] != "0" for r in rows):
            why = "loot references another table or is not a plain item"
        elif any(r["Item"] in looted for r in rows):
            why = "our gameobject_loot_template already loots the item"
        missing = []
        if not why:
            for r in rows:
                i = r["Item"]
                if i in hf_sparse or has_row("ItemSparse", i):
                    continue
                if not has_row("Item", i):
                    why = f"item {i} has no Item.db2 row (no ItemSparse clone possible)"
                    break
                missing.append(i)
        if why:
            report.append(f"skip\t{tag}\t{why}")
            counts["skip: " + re.sub(r"\d+", "N", why)] += 1
            continue
        chest_final.append((entry, ot, lt, loot_id, rows, missing))

    # ---- quest-serving gameobjects (everything that is not a chest candidate) ----
    obj_final = []
    for entry in sorted(lw_sp, key=int):
        if entry in chest_seen:
            continue
        ot, lt = our_tpl.get(entry), lw_tpl.get(entry)
        name = (ot or lt or {}).get("name", "") or ""
        tag = f"{entry}\t{name}"
        if ot is None or ot["type"] not in USED_TYPES:
            continue
        why = []
        if entry in our_obj:
            why.append("objective")
        if qitems.get(entry):
            why.append("questitem")
        if ot["type"] == "10" and ot["Data1"] not in (None, "0") and ot["Data1"] in quests:
            why.append("goober_quest")
        if ot["type"] == "10" and ot["Data10"] not in (None, "0") and effects.get(int(ot["Data10"]), set()) & CREDIT_EFFECTS:
            why.append("goober_credit")
        if name_key(name) in z_names or entry in z_ids or ot["displayId"] in z_ids:
            why.append("zygor")
        if not why:
            continue
        if entry in spawned:
            report.append(f"skip\t{tag}\twe already spawn the entry on the map")
            counts["skip: already on the map"] += 1
            continue
        names = {(s["ScriptName"] or "").strip() for s in lw_sp[entry]} - {""}
        bad_names = sorted(n for n in names if IDENT.match(n)
                           and subprocess.run(["rg", "-q", "-F", f'"{n}"', str(TREE / "src/server/scripts")]).returncode)
        if bad_names:
            report.append(f"skip\t{tag}\ta LoreWalker spawn needs C++ ScriptName {','.join(bad_names)} we lack")
            counts["skip: needs a C++ ScriptName we lack"] += 1
            continue
        obj_final.append((entry, ot, lt, why))

    out_sp, out_addon, out_tpl_addon, out_smart, out_ai = [], [], [], [], []
    out_tpl, out_loot, sparse = [], [], []
    guid = base

    def emit(entry, kept):
        nonlocal guid
        nph = 0
        for s, _ in kept:
            if guid > last:
                sys.exit("guid range overflow")
            pid, pg, moved = phase_of(s)
            nph += moved
            sn = (s["ScriptName"] or "").strip()
            out_sp.append(dict(guid=str(guid), id=entry, map=s["map"].strip(), zoneId="0", areaId="0",
                               spawnDifficulties="0", phaseUseFlags=s["phaseUseFlags"].strip(), PhaseId=pid,
                               PhaseGroup=pg, terrainSwapMap=s["terrainSwapMap"].strip(), position_x=s["position_x"],
                               position_y=s["position_y"], position_z=s["position_z"], orientation=s["orientation"],
                               rotation0=s["rotation0"], rotation1=s["rotation1"], rotation2=s["rotation2"],
                               rotation3=s["rotation3"], spawntimesecs=s["spawntimesecs"],
                               animprogress=s["animprogress"], state=s["state"],
                               ScriptName=sn if IDENT.match(sn) else "", StringId=None, VerifiedBuild="0"))
            if s["guid"] in lw_addon:
                ad = dict(lw_addon[s["guid"]])
                ad["guid"] = str(guid)
                out_addon.append(ad)
            guid += 1
        return nph

    # Entry order, then LoreWalker guid order, regardless of the path an entry took.
    plan = {c[0]: ("chest", c) for c in chest_final}
    plan.update({o[0]: ("obj", o) for o in obj_final})
    seen_sparse = set()
    for entry in sorted(plan, key=int):
        kind, payload = plan[entry]
        note = []
        if kind == "chest":
            _, ot, lt, loot_id, rows, missing = payload
            kept, bad, dup = dedupe(lw_sp[entry], CHEST_DUP_YD, maps)
            if any(r["Item"] in creature_drop for r in rows):
                note.append("creature-drop")
            for i in missing:
                if i not in seen_sparse:
                    seen_sparse.add(i)
                    sparse.append(i)
            data2 = lt["Data2"]
            out_tpl.append((entry, loot_id, data2, ot["Data1"] != "0"))
            for r in rows:
                r2 = dict(r)
                r2["Entry"] = loot_id
                out_loot.append(r2)
            nph = emit(entry, kept)
            for n, w in ((bad, "malformed rows dropped"), (dup, f"duplicate spawns within {CHEST_DUP_YD:g} yd dropped"),
                         (nph, "spawns to phase 0")):
                if n:
                    note.append(f"{n} {w}")
            if missing:
                note.append("item_sparse clone " + ",".join(missing))
            d1 = "kept ours" if ot["Data1"] != "0" else ("entry" if loot_id == entry else "LoreWalker Data1")
            report.append(f"add\t{entry}\t{ot['name']}\tchest: loot {loot_id} ({d1}), {len(kept)} spawns, "
                          f"{len(rows)} loot rows, Data2 {data2}" + (" (" + "; ".join(note) + ")" if note else ""))
            counts["add: chest"] += 1
            continue
        _, ot, lt, why = payload
        name = ot["name"] or ""
        key = name_key(name)
        kept, bad, dup = dedupe(lw_sp[entry], OBJECT_DUP_YD, maps)
        total = len(kept)
        kept = [(s, p) for s, p in kept if not any(math.dist(p, q) < OBJECT_DUP_YD for q in named.get(key, ()))]
        same = total - len(kept)
        if not kept:
            report.append(f"skip\t{entry}\t{name}\tno LoreWalker spawn left ({bad} malformed, {dup} duplicate, {same} on ours)")
            counts["skip: no spawn left"] += 1
            continue
        nph = emit(entry, kept)
        for n, w in ((bad, "malformed rows dropped"), (dup, "same-spot duplicates dropped"),
                     (same, "on one of our same-named spawns, dropped"), (nph, "spawns to phase 0")):
            if n:
                note.append(f"{n} {w}")
        if entry in lw_tpl_addon and entry not in our_tpl_addon:
            fl = int(lw_tpl_addon[entry]["flags"])
            if fl & BLOCKING_FLAGS:
                note.append(f"template addon not ported (flags {fl:#x} block use)")
            else:
                out_tpl_addon.append(lw_tpl_addon[entry])
                note.append(f"template addon flags {fl:#x}")
        if entry in lw_smart and entry not in our_smart and not ot["AIName"]:
            out_smart += lw_smart[entry]
            out_ai.append(entry)
            note.append(f"{len(lw_smart[entry])} SmartAI rows")
        if lt:
            diff = [f"{c} ours {ot[c]} LoreWalker {lt.get(c)}" for c in ["type", "displayId"] + data
                    if c in lt and (ot[c] or "") != (lt[c] or "") and c != "Data30"]
            if diff:
                note.append("template differs (kept ours): " + ", ".join(diff))
        counts["add: type " + ot["type"]] += 1
        for w in why:
            counts["why: " + w] += 1
        report.append(f"add\t{entry}\t{name}\ttype {ot['type']}, {'+'.join(why)}: {len(kept)} spawns"
                      + (" (" + "; ".join(note) + ")" if note else ""))

    out = ["-- Quest chests and quest-serving gameobjects ported from LoreWalker on maps " + ", ".join(maps) + ": chest",
           "-- loot ids and restock times, gameobject_loot_template rows, spawns, gameobject_addon, missing template addons",
           "-- and gameobject SmartAI. Generated by contrib/bots/gen_lw_khaz_algar_quest_gameobjects.py; guid block "
           f"{base}..{last} is reserved to this file.", ""]
    for entry, loot_id, d2, had in out_tpl:
        if had:
            out.append(f"UPDATE `gameobject_template` SET `Data2` = {d2} WHERE `entry` = {entry} AND `Data2` = 0;")
        else:
            out.append(f"UPDATE `gameobject_template` SET `Data1` = {loot_id}, `Data2` = {d2} WHERE `entry` = {entry} "
                       "AND `Data1` = 0;")
    lids = ", ".join(sorted({r["Entry"] for r in out_loot}, key=int))
    if lids:
        out.append(f"DELETE FROM `gameobject_loot_template` WHERE `Entry` IN ({lids});")
        out.append(insert("gameobject_loot_template", out_loot, list(out_loot[0].keys())))
    out.append(f"DELETE FROM `gameobject_addon` WHERE `guid` BETWEEN {base} AND {last};")
    out.append(f"DELETE FROM `gameobject` WHERE `guid` BETWEEN {base} AND {last};")
    if out_sp:
        out.append(insert("gameobject", out_sp, SPAWN_COLS))
    if out_addon:
        out.append(insert("gameobject_addon", out_addon, list(out_addon[0].keys())))
    if out_tpl_addon:
        out.append("DELETE FROM `gameobject_template_addon` WHERE `entry` IN (%s);"
                   % ", ".join(r["entry"] for r in out_tpl_addon))
        out.append(insert("gameobject_template_addon", out_tpl_addon, list(out_tpl_addon[0].keys())))
    if out_ai:
        e = ", ".join(out_ai)
        out.append(f"UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` IN ({e}) AND `AIName` = '';")
        out.append(f"DELETE FROM `smart_scripts` WHERE `source_type` = 1 AND `entryorguid` IN ({e});")
        out.append(insert("smart_scripts", out_smart, list(out_smart[0].keys())))
    Path(a.out).write_text("\n".join(out) + "\n")

    hf = ["-- item_sparse clones for quest chest loot items that have an Item.db2 row but no ItemSparse row.",
          "-- Generated by contrib/bots/gen_lw_khaz_algar_quest_gameobjects.py.", ""]
    if sparse:
        names = {}
        for i in sparse:
            r = ours(a.stack, f"SELECT Description FROM quest_objectives WHERE Type = 1 AND ObjectID = {i} "
                              "AND Description <> '' LIMIT 1")
            names[i] = r[0]["Description"] if r else f"Item {i}"
        hf.append(f"DELETE FROM `item_sparse` WHERE `ID` IN ({', '.join(sparse)});")
        for i in sparse:
            hf.append("DROP TEMPORARY TABLE IF EXISTS `tmp_item_sparse_proto`;")
            hf.append(f"CREATE TEMPORARY TABLE `tmp_item_sparse_proto` AS SELECT * FROM `item_sparse` WHERE `ID` = {PROTO_ITEM};")
            hf.append(f"UPDATE `tmp_item_sparse_proto` SET `ID` = {i}, `Display` = {lit(names[i])}, `Description` = '', "
                      f"`Stackable` = 20, `MaxCount` = 20, `Flags1` = 67648, `Flags2` = 8192, `Bonding` = 4, "
                      f"`OverallQualityID` = 1, `ExpansionID` = 9, `VerifiedBuild` = {SPARSE_BUILD};")
            hf.append("INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;")
            hf.append("DROP TEMPORARY TABLE `tmp_item_sparse_proto`;")
        hf.append(f"DELETE FROM `hotfix_data` WHERE `Id` BETWEEN {hbase} AND {hbase + 999};")
        hf.append("INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES")
        hf.append(",\n".join(f"({hbase + k}, {hbase + k}, {sparse_hash}, {i}, 1, {SPARSE_BUILD})"
                             for k, i in enumerate(sparse)) + ";")
    Path(a.hotfix_out).write_text("\n".join(hf) + "\n")
    if a.report:
        Path(a.report).write_text("action\tentry\tname\tdetail\n" + "\n".join(report) + "\n")
    print(f"ported {len(chest_final)} chests ({len(out_loot)} loot rows, {len(sparse)} item_sparse clones), "
          f"{len(obj_final)} quest objects planned, {len(out_sp)} spawns, {len(out_addon)} gameobject_addon, "
          f"{len(out_tpl_addon)} template addons, {len(out_smart)} SmartAI rows", file=sys.stderr)
    for k, v in sorted(counts.items()):
        print(f"  {v}\t{k}", file=sys.stderr)


if __name__ == "__main__":
    main()
