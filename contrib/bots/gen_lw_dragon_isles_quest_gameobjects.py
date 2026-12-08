#!/usr/bin/env python3
"""Generate the world migration that ports LoreWalker's map-2444 spawns of quest-serving gameobjects.

Input is an export of LoreWalker's rows (tab-separated, with a header) for the gameobject entries LoreWalker
spawns on the map and we do not (`missing_ids.txt`, comma-separated): `lw_gameobject.tsv`,
`lw_gameobject_template.tsv`, `lw_gameobject_addon.tsv`, `lw_gameobject_template_addon.tsv`,
`lw_smart_scripts_go.tsv`, `lw_gameobject_questitem.tsv`. Our side is read from a slice's world DB.

An entry is ported when our gameobject_template has it, its type is one a player uses (2 questgiver, 3 chest,
10 goober, 22 spellcaster) and quest content uses it, one of:
  - objective:     one of our quest_objectives of Type 2 (QUEST_OBJECTIVE_GAMEOBJECT) names it;
  - questitem:     gameobject_questitem (ours or LoreWalker's) names it;
  - goober_quest:  a goober whose Data1 questID is one of our quests;
  - goober_credit: a goober whose Data10 spell has a QUEST_COMPLETE (16), SEND_EVENT (61), KILL_CREDIT (90)
                   or KILL_CREDIT2 (134) effect (SpellEffect.db2);
  - zygor:         a `click` line of the Dragonflight Zygor leveling, dailies or achievement guides names it,
                   by `##id` (entry or displayId) or by name alone (the guide compiler's name key).
For each, this ports:
  - the spawns (our guids from GUID_BASE, in entry then LoreWalker guid order): zoneId/areaId 0,
    spawnDifficulties '0'; PhaseId/PhaseGroup kept when the pair is one of our own map spawns' or the PhaseId
    is in our phase_area, else 0. A row with a non-unit rotation quaternion is a column-shifted LoreWalker
    import and is dropped; a spawn within DUP_YD of one already ported for the entry, or of one of our map
    spawns carrying the same name, is dropped;
  - gameobject_addon of a ported spawn (keyed to our guid);
  - gameobject_template_addon when ours has no row, unless its flags make the object unusable;
  - gameobject SmartAI (smart_scripts source_type 1, AIName) when ours has neither.
Template fields are never written: differences are listed in the report.

The generator's own guid range is not counted as ours, so a rerun on a database that applied the migration
writes the same file.

Usage:
  gen_lw_dragon_isles_quest_gameobjects.py --stack slice-i1611 --lw-dir build/i1611 --out WORLD.sql \
      [--report FILE.tsv] [--zygor DIR]
"""
import argparse
import collections
import csv
import glob
import math
import re
import subprocess
import sys
from pathlib import Path

REPO = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(REPO / "dev-tools/wowdb2"))
from wowdb2.db2 import open_table  # noqa: E402

MAP = 2444
GUID_BASE = 99520000
GUID_LAST = 99529999
DUP_YD = 1.5
USED_TYPES = {"2", "3", "10", "22"}
CREDIT_EFFECTS = {16, 61, 90, 134}
BLOCKING_FLAGS = 0x1 | 0x2 | 0x4 | 0x10
IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
TREE = Path(__file__).resolve().parents[2]
ZYGOR = REPO / "client/_retail_/Interface/AddOns/ZygorGuidesViewer/Guides-Retail"
DATA = ["Data%d" % i for i in range(35)]
TPL_COLS = ["type", "displayId", "name", "castBarCaption", "size"] + DATA + ["ContentTuningId", "RequiredLevel"]
SPAWN_COLS = ["guid", "id", "map", "zoneId", "areaId", "spawnDifficulties", "phaseUseFlags", "PhaseId", "PhaseGroup",
              "terrainSwapMap", "position_x", "position_y", "position_z", "orientation", "rotation0", "rotation1",
              "rotation2", "rotation3", "spawntimesecs", "animprogress", "state", "ScriptName", "StringId",
              "VerifiedBuild"]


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
    with open(path, newline="") as f:
        lines = f.read().splitlines()
    head = lines[0].split("\t")
    return [dict(zip(head, map(unesc, l.split("\t")))) for l in lines[1:] if l]


def ours(stack, sql, db="world"):
    out = subprocess.run([str(REPO / "tools/observe/observe"), stack, "db", "--database", db, sql],
                         check=True, capture_output=True, text=True, errors="replace").stdout
    return parse(out)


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


def zygor_clicks(root):
    """(name keys, ids) of every `click` line of the Dragonflight leveling, dailies and achievement guides."""
    names, ids = set(), set()
    for f in sorted(glob.glob(str(root / "**/*DRAGON*.lua"), recursive=True)):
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


def well_formed(s):
    try:
        q = sum(float(s["rotation%d" % i]) ** 2 for i in range(4))
        float(s["position_x"]), float(s["position_y"]), float(s["position_z"])
    except (TypeError, ValueError):
        return False
    return abs(q - 1.0) < 0.05 and str(s["map"]).strip() == str(MAP)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--lw-dir", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report")
    ap.add_argument("--zygor", default=str(ZYGOR))
    a = ap.parse_args()
    d = Path(a.lw_dir)

    missing = [e.strip() for e in (d / "missing_ids.txt").read_text().split(",") if e.strip()]
    ids = ", ".join(missing)
    own = f"guid BETWEEN {GUID_BASE} AND {GUID_LAST}"
    lw_sp = collections.defaultdict(list)
    for r in sorted(tsv(d / "lw_gameobject.tsv"), key=lambda r: int(r["guid"])):
        lw_sp[r["id"]].append(r)
    lw_tpl = {r["entry"]: r for r in tsv(d / "lw_gameobject_template.tsv")}
    lw_addon = {r["guid"]: r for r in tsv(d / "lw_gameobject_addon.tsv")}
    lw_tpl_addon = {r["entry"]: r for r in tsv(d / "lw_gameobject_template_addon.tsv")}
    lw_smart = collections.defaultdict(list)
    for r in tsv(d / "lw_smart_scripts_go.tsv"):
        if r["source_type"] == "1":
            lw_smart[r["entryorguid"]].append(r)
    qitem = {r["GameObjectEntry"] for r in tsv(d / "lw_gameobject_questitem.tsv")}

    cols = ", ".join(["entry", "AIName", "ScriptName"] + TPL_COLS)
    our_tpl = {r["entry"]: r for r in ours(a.stack, f"SELECT {cols} FROM gameobject_template WHERE entry IN ({ids})")}
    our_obj = {r["ObjectID"] for r in ours(a.stack, f"SELECT DISTINCT ObjectID FROM quest_objectives WHERE Type = 2 "
                                                    f"AND ObjectID IN ({ids})")}
    qitem |= {r["GameObjectEntry"] for r in ours(a.stack, f"SELECT DISTINCT GameObjectEntry FROM gameobject_questitem "
                                                          f"WHERE GameObjectEntry IN ({ids})")}
    quests = {r["ID"] for r in ours(a.stack, "SELECT ID FROM quest_template")}
    on_map = {r["id"] for r in ours(a.stack, f"SELECT DISTINCT id FROM gameobject WHERE map = {MAP} AND NOT ({own}) "
                                             f"AND id IN ({ids})")}
    our_phases = {(r["PhaseId"], r["PhaseGroup"]) for r in ours(
        a.stack, f"SELECT DISTINCT PhaseId, PhaseGroup FROM gameobject WHERE map = {MAP} AND NOT ({own}) UNION "
                 f"SELECT DISTINCT PhaseId, PhaseGroup FROM creature WHERE map = {MAP}")}
    phase_area = {r["PhaseId"] for r in ours(a.stack, "SELECT DISTINCT PhaseId FROM phase_area")}
    our_smart = {r["entryorguid"] for r in ours(
        a.stack, f"SELECT DISTINCT entryorguid FROM smart_scripts WHERE source_type = 1 AND entryorguid IN ({ids})")}
    our_tpl_addon = {r["entry"] for r in ours(a.stack, f"SELECT entry FROM gameobject_template_addon WHERE entry IN ({ids})")}
    # Our own map spawns by name key: a LoreWalker spawn standing on one of them is the same object under another entry.
    named = collections.defaultdict(list)
    for r in ours(a.stack, f"SELECT t.name, g.position_x, g.position_y, g.position_z FROM gameobject g JOIN "
                           f"gameobject_template t ON t.entry = g.id WHERE g.map = {MAP} AND NOT (g.{own})"):
        named[name_key(r["name"])].append((float(r["position_x"]), float(r["position_y"]), float(r["position_z"])))

    effects = collections.defaultdict(set)
    for r in open_table("SpellEffect").records:
        effects[r["SpellID"]].add(r["Effect"])
    z_names, z_ids = zygor_clicks(Path(a.zygor))

    report, out_sp, out_addon, out_tpl_addon, out_smart, out_ai = [], [], [], [], [], []
    counts = collections.Counter()
    guid = GUID_BASE
    for entry in sorted(missing, key=int):
        ot, lt = our_tpl.get(entry), lw_tpl.get(entry)
        name = (ot or lt or {}).get("name", "") or ""
        tag = f"{entry}\t{name}"
        if ot is None:
            report.append(f"skip\t{tag}\tno gameobject_template of ours")
            counts["skip: no gameobject_template of ours"] += 1
            continue
        if ot["type"] not in USED_TYPES:
            counts[f"skip: type {ot['type']} is not a used type"] += 1
            continue
        why = []
        if entry in our_obj:
            why.append("objective")
        if entry in qitem:
            why.append("questitem")
        if ot["type"] == "10" and ot["Data1"] not in (None, "0") and ot["Data1"] in quests:
            why.append("goober_quest")
        if ot["type"] == "10" and ot["Data10"] not in (None, "0") and effects.get(int(ot["Data10"]), set()) & CREDIT_EFFECTS:
            why.append("goober_credit")
        if name_key(name) in z_names or entry in z_ids or ot["displayId"] in z_ids:
            why.append("zygor")
        if not why:
            counts["skip: no quest use"] += 1
            continue
        if entry in on_map:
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
        kept, bad, dup, same, nph = [], 0, 0, 0, 0
        key = name_key(name)
        for s in lw_sp[entry]:
            if not well_formed(s):
                bad += 1
                continue
            p = (float(s["position_x"]), float(s["position_y"]), float(s["position_z"]))
            if any(math.dist(p, q) < DUP_YD for _, q in kept):
                dup += 1
                continue
            if any(math.dist(p, q) < DUP_YD for q in named.get(key, ())):
                same += 1
                continue
            kept.append((s, p))
        if not kept:
            report.append(f"skip\t{tag}\tno LoreWalker spawn left ({bad} malformed, {dup} duplicate, {same} on ours)")
            counts["skip: no spawn left"] += 1
            continue
        for s, _ in kept:
            if guid > GUID_LAST:
                sys.exit("guid range overflow")
            pid, pg = (s["PhaseId"] or "0").strip(), (s["PhaseGroup"] or "0").strip()
            if (pid, pg) != ("0", "0") and (pid, pg) not in our_phases and not (pg == "0" and pid in phase_area):
                pid, pg = "0", "0"
                nph += 1
            sn = (s["ScriptName"] or "").strip()
            out_sp.append(dict(guid=str(guid), id=entry, map=str(MAP), zoneId="0", areaId="0", spawnDifficulties="0",
                               phaseUseFlags=s["phaseUseFlags"].strip(), PhaseId=pid, PhaseGroup=pg,
                               terrainSwapMap=s["terrainSwapMap"].strip(), position_x=s["position_x"],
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
        note = []
        for n, what in ((bad, "malformed rows dropped"), (dup, "same-spot duplicates dropped"),
                        (same, "on one of our same-named spawns, dropped"), (nph, "spawns to phase 0")):
            if n:
                note.append(f"{n} {what}")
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
            diff = [f"{c} ours {ot[c]} LoreWalker {lt.get(c)}" for c in TPL_COLS
                    if c in lt and (ot[c] or "") != (lt[c] or "") and c != "Data30"]
            if diff:
                note.append("template differs (kept ours): " + ", ".join(diff))
        counts["add: " + ot["type"]] += 1
        for w in why:
            counts["why: " + w] += 1
        report.append(f"add\t{tag}\ttype {ot['type']}, {'+'.join(why)}: {len(kept)} spawns"
                      + (" (" + "; ".join(note) + ")" if note else ""))

    out = ["-- Map 2444 (Dragon Isles) spawns of the quest-serving gameobjects LoreWalker spawns there and we did not:",
           "-- objective, questitem, goober quest/credit-spell and Zygor `click` entries of a used type (2, 3, 10, 22),",
           "-- with their gameobject_addon, missing template addons and gameobject SmartAI.",
           "-- Generated by contrib/bots/gen_lw_dragon_isles_quest_gameobjects.py; guid block "
           f"{GUID_BASE}..{GUID_LAST} is reserved to this file.", ""]
    out.append(f"DELETE FROM `gameobject_addon` WHERE `guid` BETWEEN {GUID_BASE} AND {GUID_LAST};")
    out.append(f"DELETE FROM `gameobject` WHERE `guid` BETWEEN {GUID_BASE} AND {GUID_LAST};")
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
        out.append(f"UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` IN ({e});")
        out.append(f"DELETE FROM `smart_scripts` WHERE `source_type` = 1 AND `entryorguid` IN ({e});")
        out.append(insert("smart_scripts", out_smart, list(out_smart[0].keys())))
    Path(a.out).write_text("\n".join(out) + "\n")
    if a.report:
        Path(a.report).write_text("action\tentry\tname\tdetail\n" + "\n".join(report) + "\n")
    print(f"ported {sum(v for k, v in counts.items() if k.startswith('add'))} entries, {len(out_sp)} spawns, "
          f"{len(out_addon)} gameobject_addon, {len(out_tpl_addon)} template addons, {len(out_smart)} SmartAI rows",
          file=sys.stderr)
    for k, v in sorted(counts.items()):
        print(f"  {v}\t{k}", file=sys.stderr)


if __name__ == "__main__":
    main()
