#!/usr/bin/env python3
"""Generate the world migration that ports LoreWalker's spawns of quest-objective gameobjects.

A quest objective of Type 2 (QUEST_OBJECTIVE_GAMEOBJECT) is credited when the player uses a gameobject of
that entry; with no spawn the bot's guide step ends in `objective_no_credit`. For every entry that one of
our Type 2 objectives names, that our gameobject_template has and that we spawn nowhere, while LoreWalker
spawns it on the map, this ports:
  - the gameobject spawns (our guids from GUID_BASE): phase 0 unless the reference (PhaseId, PhaseGroup)
    pair is one of our own spawns on the map; spawntimesecs, state and rotation from LoreWalker. A row with
    a non-unit rotation quaternion is a column-shifted LoreWalker import and is dropped; a spawn within 1 yd
    of one already ported for the entry (the same object in another LoreWalker phase) is dropped;
  - gameobject SmartAI (smart_scripts source_type 1 rows and AIName) when ours has neither;
  - `conditions` rows on the gameobject entry when ours has none;
  - gameobject_template_addon when ours has no row, unless its flags make the object unusable
    (GO_FLAG_IN_USE, GO_FLAG_LOCKED, GO_FLAG_INTERACT_COND, GO_FLAG_NOT_SELECTABLE).
Template field differences are listed in the report, never written: our templates are the newer build.

Skipped, with the reason in the report: no Type 2 objective of ours names the entry; no gameobject_template
of ours; our template type differs from LoreWalker's; we already spawn the entry (any map); LoreWalker's
template or a spawn needs a C++ ScriptName we lack; no well-formed spawn left; a SmartAI row keyed on a
LoreWalker spawn guid.
A spawn ScriptName that is not an identifier (comment debris of LoreWalker's import, e.g. ` 47213)`) is
ignored and noted.

Usage:
  gen_lw_objective_gameobjects.py --stack i1519 --map 2444 --out WORLD.sql [--report FILE.tsv]
      [--guid-base N --guid-last N --entries E1,E2,...]
Another map or entry list needs its own guid range, so its DELETE never touches another run's spawns.
"""
import argparse
import math
import re
import subprocess
import sys
from pathlib import Path

from wowroot import REPO  # noqa: E402
GUID_BASE = 99473000
GUID_LAST = 99474999
BLOCKING_FLAGS = 0x1 | 0x2 | 0x4 | 0x10
DATA = ["Data%d" % i for i in range(35)]
IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
TREE = Path(__file__).resolve().parents[2]
TPL_COLS = ["type", "displayId", "name", "size"] + DATA + ["RequiredLevel"]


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


def parse_file(path):
    """The rows of an exported `mysql -B` file: split on the line feed only (a field can hold another line separator);
    a raw line break inside a field (a short row) joins the next line to it as a space."""
    lines = Path(path).read_text(errors="replace").split("\n")
    head = lines[0].split("\t")
    rows, cur = [], ""
    for l in lines[1:]:
        cur = cur + " " + l if cur else l
        if cur.count("\t") < len(head) - 1:
            continue
        rows.append(dict(zip(head, map(unesc, cur.split("\t")))))
        cur = ""
    return rows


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


def has_script(name):
    """Whether the C++ scripts of this tree register `name`."""
    return subprocess.run(["rg", "-q", "-F", f'"{name}"', str(TREE / "src/server/scripts")]).returncode == 0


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


def well_formed(s):
    try:
        q = sum(float(s["rotation%d" % i]) ** 2 for i in range(4))
    except ValueError:
        return False
    return abs(q - 1.0) < 0.05


def by(rows, key):
    d = {}
    for r in rows:
        d.setdefault(r[key], []).append(r)
    return d


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--map", type=int, required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report")
    ap.add_argument("--guid-base", type=int, default=GUID_BASE)
    ap.add_argument("--guid-last", type=int, default=GUID_LAST)
    ap.add_argument("--entries", help="comma-separated gameobject entries: only these are ported")
    a = ap.parse_args()

    only = f"AND g.id IN ({','.join(str(int(e)) for e in a.entries.split(','))}) " if a.entries else ""
    lw_sp = by(lw(f"SELECT g.* FROM gameobject g WHERE g.map = {a.map} {only}AND g.id IN "
                  f"(SELECT ObjectID FROM quest_objectives WHERE Type = 2) ORDER BY g.guid"), "id")
    if not lw_sp:
        sys.exit("LoreWalker has no quest-objective gameobject spawns on the map")
    ids = ", ".join(sorted(lw_sp, key=int))
    cols = ", ".join(["entry", "AIName", "ScriptName"] + TPL_COLS)
    lw_tpl = {r["entry"]: r for r in lw(f"SELECT {cols} FROM gameobject_template WHERE entry IN ({ids})")}
    our_tpl = {r["entry"]: r for r in ours(a.stack, f"SELECT {cols} FROM gameobject_template WHERE entry IN ({ids})")}
    our_obj = by(ours(a.stack, f"SELECT ObjectID, QuestID FROM quest_objectives WHERE Type = 2 AND ObjectID IN ({ids})"),
                 "ObjectID")
    spawned = {r["id"] for r in ours(a.stack, f"SELECT DISTINCT id FROM gameobject WHERE id IN ({ids}) "
                                          f"AND guid NOT BETWEEN {a.guid_base} AND {a.guid_last}")}
    our_phases = {(r["PhaseId"], r["PhaseGroup"]) for r in ours(
        a.stack, f"SELECT DISTINCT PhaseId, PhaseGroup FROM gameobject WHERE map = {a.map} UNION "
                 f"SELECT DISTINCT PhaseId, PhaseGroup FROM creature WHERE map = {a.map}")}
    our_smart = {r["entryorguid"] for r in ours(
        a.stack, f"SELECT DISTINCT entryorguid FROM smart_scripts WHERE source_type = 1 AND entryorguid IN ({ids})")}
    our_cond = {r["SourceEntry"] for r in ours(
        a.stack, f"SELECT DISTINCT SourceEntry FROM conditions WHERE SourceEntry IN ({ids}) AND "
                 f"(SourceTypeOrReferenceId = 32 AND SourceGroup = 5 OR SourceTypeOrReferenceId = 22 AND SourceId = 1)")}
    our_addon = {r["entry"] for r in ours(a.stack, f"SELECT entry FROM gameobject_template_addon WHERE entry IN ({ids})")}
    lw_smart = by(lw(f"SELECT * FROM smart_scripts WHERE source_type = 1 AND entryorguid IN ({ids}) "
                     f"ORDER BY entryorguid, id, link"), "entryorguid")
    lw_guid_smart = {r["entryorguid"] for r in lw(
        f"SELECT DISTINCT s.entryorguid FROM smart_scripts s JOIN gameobject g ON -s.entryorguid = g.guid "
        f"WHERE s.source_type = 1 AND g.id IN ({ids})")}
    lw_cond = by(lw(f"SELECT * FROM conditions WHERE SourceEntry IN ({ids}) AND "
                    f"(SourceTypeOrReferenceId = 32 AND SourceGroup = 5 OR SourceTypeOrReferenceId = 22 AND SourceId = 1)"),
                 "SourceEntry")
    lw_addon = {r["entry"]: r for r in lw(f"SELECT * FROM gameobject_template_addon WHERE entry IN ({ids})")}

    report = []
    out_sp, out_smart, out_cond, out_addon, out_ai = [], [], [], [], []
    guid = a.guid_base
    for entry in sorted(lw_sp, key=int):
        lt, ot = lw_tpl.get(entry), our_tpl.get(entry)
        name = (ot or lt or {}).get("name", "")
        tag = f"{entry}\t{name}"
        if entry not in our_obj:
            report.append(f"skip\t{tag}\tno Type 2 quest objective of ours names the entry")
            continue
        quests = ",".join(sorted({r["QuestID"] for r in our_obj[entry]}, key=int))
        if ot is None:
            report.append(f"skip\t{tag}\tno gameobject_template of ours (quest {quests})")
            continue
        if lt is None:
            report.append(f"skip\t{tag}\tLoreWalker has no gameobject_template for its spawns (quest {quests})")
            continue
        if lt["type"] != ot["type"]:
            report.append(f"skip\t{tag}\tour template type {ot['type']} differs from LoreWalker type {lt['type']} (quest {quests})")
            continue
        if entry in spawned:
            report.append(f"skip\t{tag}\twe already spawn the entry")
            continue
        if lt["ScriptName"] and lt["ScriptName"] != ot["ScriptName"]:
            report.append(f"skip\t{tag}\tLoreWalker template needs C++ ScriptName {lt['ScriptName']} (quest {quests})")
            continue
        if any(str(-int(s["guid"])) in lw_guid_smart for s in lw_sp[entry]):
            report.append(f"skip\t{tag}\tLoreWalker SmartAI is keyed on a spawn guid (quest {quests})")
            continue
        names = {s["ScriptName"].strip() for s in lw_sp[entry]} - {""}
        junk = {n for n in names if not IDENT.match(n)}
        missing = sorted(n for n in names - junk if not has_script(n))
        if missing:
            report.append(f"skip\t{tag}\ta LoreWalker spawn needs C++ ScriptName {','.join(missing)} we lack (quest {quests})")
            continue
        note = ["LoreWalker spawn ScriptName import debris ignored"] if junk else []
        kept, bad, dup, nph = [], 0, 0, 0
        for s in lw_sp[entry]:
            if not well_formed(s):
                bad += 1
                continue
            x, y, z = float(s["position_x"]), float(s["position_y"]), float(s["position_z"])
            if any(math.dist((x, y, z), p) < 1.0 for p in (k[1] for k in kept)):
                dup += 1
                continue
            kept.append((s, (x, y, z)))
        if not kept:
            report.append(f"skip\t{tag}\tno well-formed LoreWalker spawn ({bad} column-shifted rows) (quest {quests})")
            continue
        for s, _ in kept:
            if guid > a.guid_last:
                sys.exit("guid range overflow")
            pid, pg = s["PhaseId"], s["PhaseGroup"]
            if (pid, pg) not in our_phases:
                pid, pg = "0", "0"
                nph += 1
            out_sp.append(dict(guid=str(guid), id=entry, map=str(a.map), zoneId="0", areaId="0",
                               spawnDifficulties=s["spawnDifficulties"].strip(), phaseUseFlags=s["phaseUseFlags"],
                               PhaseId=pid, PhaseGroup=pg, terrainSwapMap=s["terrainSwapMap"],
                               position_x=s["position_x"], position_y=s["position_y"], position_z=s["position_z"],
                               orientation=s["orientation"], rotation0=s["rotation0"], rotation1=s["rotation1"],
                               rotation2=s["rotation2"], rotation3=s["rotation3"],
                               spawntimesecs=s["spawntimesecs"], animprogress=s["animprogress"], state=s["state"],
                               ScriptName="" if not IDENT.match(s["ScriptName"].strip()) else s["ScriptName"].strip(), StringId=None, VerifiedBuild="0"))
            guid += 1
        if bad:
            note.append(f"{bad} column-shifted rows dropped")
        if dup:
            note.append(f"{dup} same-spot duplicates dropped")
        if nph:
            note.append(f"{nph} spawns to phase 0")
        if entry in lw_smart and entry not in our_smart and not ot["AIName"]:
            out_smart += lw_smart[entry]
            out_ai.append(entry)
            note.append(f"{len(lw_smart[entry])} SmartAI rows")
        if entry in lw_cond and entry not in our_cond:
            out_cond += lw_cond[entry]
            note.append(f"{len(lw_cond[entry])} conditions")
        if entry in lw_addon and entry not in our_addon:
            fl = int(lw_addon[entry]["flags"])
            if fl & BLOCKING_FLAGS:
                note.append(f"template addon not ported (flags {fl:#x} block use)")
            else:
                out_addon.append(lw_addon[entry])
                note.append(f"template addon flags {fl:#x}")
        diff = [f"{c} ours {ot[c]} LoreWalker {lt[c]}" for c in TPL_COLS if c != "Data30" and ot[c] != lt[c]]
        if diff:
            note.append("template differs (kept ours): " + ", ".join(diff))
        report.append(f"add\t{tag}\tquest {quests}: {len(kept)} spawns" + (" (" + "; ".join(note) + ")" if note else ""))

    out = ["-- Quest-objective gameobjects ported from LoreWalker: spawns, and the gameobject SmartAI, conditions and",
           "-- template addon our world lacks. Generated by contrib/bots/gen_lw_objective_gameobjects.py.", ""]
    out.append(f"DELETE FROM `gameobject` WHERE `guid` BETWEEN {a.guid_base} AND {a.guid_last};")
    if out_sp:
        out.append(insert("gameobject", out_sp, list(out_sp[0].keys())))
    if out_addon:
        out.append("DELETE FROM `gameobject_template_addon` WHERE `entry` IN (%s);" % ", ".join(r["entry"] for r in out_addon))
        out.append(insert("gameobject_template_addon", out_addon, list(out_addon[0].keys())))
    if out_ai:
        e = ", ".join(out_ai)
        out.append(f"UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` IN ({e});")
        out.append(f"DELETE FROM `smart_scripts` WHERE `source_type` = 1 AND `entryorguid` IN ({e});")
        out.append(insert("smart_scripts", out_smart, list(out_smart[0].keys())))
    if out_cond:
        e = ", ".join(sorted({r["SourceEntry"] for r in out_cond}, key=int))
        out.append(f"DELETE FROM `conditions` WHERE `SourceEntry` IN ({e}) AND (`SourceTypeOrReferenceId` = 32 AND "
                   f"`SourceGroup` = 5 OR `SourceTypeOrReferenceId` = 22 AND `SourceId` = 1);")
        out.append(insert("conditions", out_cond, list(out_cond[0].keys())))
    Path(a.out).write_text("\n".join(out) + "\n")
    if a.report:
        Path(a.report).write_text("action\tentry\tname\tdetail\n" + "\n".join(report) + "\n")
    adds = sum(1 for l in report if l.startswith("add"))
    skips = {}
    for l in report:
        if l.startswith("skip"):
            k = l.split("\t")[3].split(" (quest")[0]
            k = "our template type differs from LoreWalker's" if k.startswith("our template type") else k
            k = "no well-formed LoreWalker spawn" if k.startswith("no well-formed") else k
            skips[k] = skips.get(k, 0) + 1
    print(f"ported {adds} entries, {len(out_sp)} spawns, {len(out_addon)} template addons, {len(out_smart)} SmartAI rows, "
          f"{len(out_cond)} conditions; skipped {sum(skips.values())}", file=sys.stderr)
    for k, v in sorted(skips.items()):
        print(f"  {v}\t{k}", file=sys.stderr)


if __name__ == "__main__":
    main()
