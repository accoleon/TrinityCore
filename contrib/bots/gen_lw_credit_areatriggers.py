#!/usr/bin/env python3
"""Generate the world migration that ports LoreWalker's custom server areatriggers
whose SmartAI is the single row `areatrigger enter -> kill credit (action 33) /
area explored (action 15)` for a quest objective.

A custom areatrigger script (smart_scripts source_type 12) is keyed by the
areatrigger template id of an IsCustom template (AreaTrigger::GetEntry), which
the create_properties row names with IsAreatriggerCustom = 1. Every ported
trigger therefore gets one fresh id used as template id, create_properties id,
spawn id and smart_scripts entryorguid.

Ported: a trigger on the map whose only script row is event 46 (enter, no
parameters, chance 100, no flags/phase mask/link) with action 33 or 15 on the
invoker (target 7), whose conditions (source type 22) are group id+1 rows.
Skipped, with the reason in the report: a script with more than one row or any
other event/action/target; an action 33 creature that is not the ObjectID of a
creature objective in our world DB (an action 15 quest that does not exist; a creature without a creature_template); a
credit our DB already gives (smart_scripts action 33/15 with that creature or
quest, a kill credit spell effect naming it, or the creature id named in the C++ scripts); an areatrigger of ours
already within 10 yd of the spawn.

Usage:
  gen_lw_credit_areatriggers.py --stack i1510 --map 2444 --out FILE.sql [--report FILE.tsv]
"""
import argparse
import math
import re
import subprocess
import sys
from pathlib import Path

REPO = Path("/home/accoleon/wowmidnight")
ID_BASE = 99451001
ID_LAST = 99459999
NEAR = 10.0
GIVER_NEAR = 40.0


def unesc(v):
    if v == "NULL":
        return None
    return v.replace("\\t", "\t").replace("\\n", "\n").replace("\\\\", "\\")


def lw(sql):
    out = subprocess.run(
        ["docker", "exec", "lw1215-mysql", "sh", "-c",
         'mysql -uroot -p"$MYSQL_ROOT_PASSWORD" world -B -e "$0"', sql],
        check=True, capture_output=True, text=True, errors="replace").stdout
    lines = [l for l in out.splitlines() if not l.startswith("mysql: [Warning]")]
    if not lines:
        return []
    head = lines[0].split("\t")
    return [dict(zip(head, map(unesc, l.split("\t")))) for l in lines[1:]]


def ours(stack, sql):
    out = subprocess.run([str(REPO / "tools/observe/observe"), stack, "db", "--database", "world", sql],
                         check=True, capture_output=True, text=True, errors="replace").stdout
    lines = [l for l in out.splitlines() if l and not l.startswith("mysql: [Warning]")]
    if not lines:
        return []
    head = lines[0].split("\t")
    return [dict(zip(head, map(unesc, l.split("\t")))) for l in lines[1:]]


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


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--map", type=int, required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report")
    ap.add_argument("--tree", default=None)
    a = ap.parse_args()
    tree = Path(a.tree) if a.tree else Path(__file__).resolve().parents[2]

    spawns = lw(f"""SELECT a.*, cp.AreaTriggerId AS CpAt, cp.IsAreatriggerCustom AS CpCustom FROM areatrigger a
        JOIN areatrigger_create_properties cp ON cp.Id = a.AreaTriggerCreatePropertiesId AND cp.IsCustom = a.IsCustom
        WHERE a.MapId = {a.map} AND a.IsCustom = 1 AND cp.IsAreatriggerCustom = 1 ORDER BY a.SpawnId""")
    scripts = {}
    for s in lw("SELECT * FROM smart_scripts WHERE source_type = 12"):
        scripts.setdefault(s["entryorguid"], []).append(s)
    conds = {}
    for c in lw("SELECT * FROM conditions WHERE SourceTypeOrReferenceId = 22"):
        conds.setdefault(c["SourceEntry"], []).append(c)

    objs = {}
    for r in ours(a.stack, "SELECT QuestID, ObjectID FROM quest_objectives WHERE Type = 0"):
        objs.setdefault(r["ObjectID"], []).append(r["QuestID"])
    creatures = {r["entry"] for r in ours(a.stack, "SELECT entry FROM creature_template")}
    spellcredit = set()
    for eff in (90, 134):
        p = subprocess.run([str(REPO / "dev-tools/wowdb2/bin/wowdb2"), "find", "SpellEffect", "--where", f"Effect={eff}"],
                           check=True, capture_output=True, text=True)
        spellcredit |= set(re.findall(r"EffectMiscValue1=(\d+)", p.stdout))
    quests = {r["ID"] for r in ours(a.stack, "SELECT ID FROM quest_template")}
    # creature credit given by a SmartAI row: credit -> positions of the spawns of the creatures carrying
    # the row; None marks a row whose owner cannot be located (timed action list, scene, ...)
    giver_pos = {}
    for r in ours(a.stack, f"SELECT DISTINCT source_type, entryorguid, action_param1 FROM smart_scripts WHERE action_type = 33 AND source_type <> 12 AND (source_type <> 0 OR action_param1 IN (SELECT ObjectID FROM quest_objectives WHERE Type = 0))"):
        if r["source_type"] != "0":
            giver_pos[r["action_param1"]] = None
        else:
            giver_pos.setdefault(r["action_param1"], [])
    for r in ours(a.stack, f"""SELECT DISTINCT s.action_param1 AS credit, c.position_x, c.position_y, c.position_z FROM smart_scripts s
        JOIN creature c ON c.map = {a.map} AND ((s.entryorguid > 0 AND c.id = s.entryorguid) OR (s.entryorguid < 0 AND c.guid = -s.entryorguid))
        WHERE s.action_type = 33 AND s.source_type = 0"""):
        if giver_pos.get(r["credit"]) is not None:
            giver_pos[r["credit"]].append((float(r["position_x"]), float(r["position_y"]), float(r["position_z"])))
    have15 = {r["action_param1"] for r in ours(a.stack, f"SELECT DISTINCT action_param1 FROM smart_scripts WHERE action_type = 15 AND NOT (source_type = 12 AND entryorguid BETWEEN {ID_BASE} AND {ID_LAST})")}
    near = [(float(r["PosX"]), float(r["PosY"])) for r in ours(
        a.stack, f"SELECT PosX, PosY FROM areatrigger WHERE MapId = {a.map} AND SpawnId NOT BETWEEN {ID_BASE} AND {ID_LAST}")]

    report, cand = [], []
    for sp in spawns:
        sid, tid = sp["SpawnId"], sp["CpAt"]
        rows = scripts.get(tid, [])
        tag = f"{sid}\t{tid}"
        if not rows:
            report.append(f"skip\t{tag}\tno smart_scripts row")
            continue
        if len(rows) != 1:
            report.append(f"skip\t{tag}\t{len(rows)} script rows (events/actions beyond enter -> credit)")
            continue
        r = rows[0]
        if r["action_type"] not in ("33", "15"):
            report.append(f"skip\t{tag}\taction {r['action_type']} is not a credit")
            continue
        shape_ok = (r["event_type"] == "46" and r["event_chance"] == "100" and r["link"] == "0"
                    and r["event_phase_mask"] == "0" and r["event_flags"] == "0" and r["target_type"] == "7"
                    and all(r[f"event_param{i}"] == "0" for i in range(1, 6)) and not r["event_param_string"]
                    and all(r[f"action_param{i}"] == "0" for i in range(2, 8)))
        if not shape_ok:
            report.append(f"skip\t{tag}\tevent/target/params beyond simple enter -> credit")
            continue
        cs = conds.get(tid, [])
        if any(not (c["SourceGroup"] == str(int(r["id"]) + 1) and c["SourceId"] == "12") for c in cs):
            report.append(f"skip\t{tag}\tcondition rows not keyed to this script row")
            continue
        credit = r["action_param1"]
        if r["action_type"] == "33":
            if credit not in objs:
                report.append(f"skip\t{tag}\tcreature {credit} is not a creature objective in our DB")
                continue
            if credit not in creatures:
                report.append(f"skip\t{tag}\tcreature {credit} has no creature_template in our DB")
                continue
            if credit in spellcredit:
                report.append(f"skip\t{tag}\tcreature {credit} credit already given by a kill credit spell effect")
                continue
            if credit in giver_pos:
                gp = giver_pos[credit]
                gx, gy, gz = float(sp["PosX"]), float(sp["PosY"]), float(sp["PosZ"])
                if gp is None:
                    report.append(f"skip\t{tag}\tcreature {credit} credit given by a smart_scripts row of unlocatable owner")
                    continue
                if any(math.dist((gx, gy, gz), q) < GIVER_NEAR for q in gp):
                    report.append(f"skip\t{tag}\tcreature {credit} credit already given by a smart_scripts row within {GIVER_NEAR:g} yd")
                    continue
        else:
            if credit not in quests:
                report.append(f"skip\t{tag}\tquest {credit} is not in our DB")
                continue
            if credit in have15:
                report.append(f"skip\t{tag}\tquest {credit} already given by a smart_scripts row")
                continue
        x, y = float(sp["PosX"]), float(sp["PosY"])
        if any(math.hypot(x - ox, y - oy) < NEAR for ox, oy in near):
            report.append(f"skip\t{tag}\tan areatrigger of ours is within {NEAR:g} yd")
            continue
        cand.append((sp, r, cs, credit))

    ids = sorted({c[3] for c in cand if c[1]["action_type"] == "33"})
    if ids:
        pat = r"\b(" + "|".join(ids) + r")\b"
        found = set()
        for d in ("src/server/scripts", "src/server/game"):
            p = subprocess.run(["rg", "-oh", "-w", pat, str(tree / d), "--glob", "*.cpp", "--glob", "*.h"],
                               capture_output=True, text=True)
            found |= set(p.stdout.split())
    else:
        found = set()

    final = []
    for sp, r, cs, credit in cand:
        if r["action_type"] == "33" and credit in found:
            report.append(f"skip\t{sp['SpawnId']}\t{sp['CpAt']}\tcreature {credit} named in a C++ source")
            continue
        final.append((sp, r, cs, credit))
    prev = []
    if Path(a.out).exists():
        prev = re.findall(r"\(LoreWalker (\d+)\)", Path(a.out).read_text())
    rank = {x: i for i, x in enumerate(prev)}
    final.sort(key=lambda f: (rank.get(f[0]["SpawnId"], len(rank) + 1), int(f[0]["SpawnId"])))
    if ID_BASE + len(final) - 1 > ID_LAST:
        sys.exit("id range overflow")

    cp_rows, sp_rows, sm_rows, cd_rows, tp_rows = [], [], [], [], []
    for i, (sp, r, cs, credit) in enumerate(final):
        nid = str(ID_BASE + i)
        cp = lw(f"SELECT * FROM areatrigger_create_properties WHERE Id = {sp['AreaTriggerCreatePropertiesId']} AND IsCustom = 1")[0]
        cp.update(Id=nid, AreaTriggerId=nid)
        cp_rows.append(cp)
        tp_rows.append({"Id": nid, "IsCustom": "1", "Flags": "0", "ActionSetId": "0", "ActionSetFlags": "0", "VerifiedBuild": "0"})
        sp2 = {k: sp[k] for k in sp if k not in ("CpAt", "CpCustom")}
        sp2.update(SpawnId=nid, AreaTriggerCreatePropertiesId=nid, SpawnDifficulties="0",
                   Comment=f"credit {r['action_type']}/{credit} (LoreWalker {sp['SpawnId']})")
        sp_rows.append(sp2)
        r2 = dict(r)
        r2.update(entryorguid=nid)
        sm_rows.append(r2)
        for c in cs:
            c2 = dict(c)
            c2.update(SourceEntry=nid)
            cd_rows.append(c2)
        report.append(f"add\t{sp['SpawnId']}\t{sp['CpAt']}\tid {nid} action {r['action_type']} credit {credit} "
                      f"at {sp['PosX']},{sp['PosY']},{sp['PosZ']}")

    def cols(rows):
        return list(rows[0].keys())

    out = [
        "-- Custom server areatriggers ported from LoreWalker: enter -> kill credit / area explored for a quest",
        "-- objective. Generated by contrib/bots/gen_lw_credit_areatriggers.py.",
        "",
        f"DELETE FROM `smart_scripts` WHERE `source_type` = 12 AND `entryorguid` BETWEEN {ID_BASE} AND {ID_LAST};",
        f"DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` BETWEEN {ID_BASE} AND {ID_LAST} AND `SourceId` = 12;",
        f"DELETE FROM `areatrigger` WHERE `SpawnId` BETWEEN {ID_BASE} AND {ID_LAST};",
        f"DELETE FROM `areatrigger_create_properties` WHERE `Id` BETWEEN {ID_BASE} AND {ID_LAST} AND `IsCustom` = 1;",
        f"DELETE FROM `areatrigger_template` WHERE `Id` BETWEEN {ID_BASE} AND {ID_LAST} AND `IsCustom` = 1;",
    ]
    if final:
        out.append(insert("areatrigger_template", tp_rows, cols(tp_rows)))
        out.append(insert("areatrigger_create_properties", cp_rows, cols(cp_rows)))
        out.append(insert("areatrigger", sp_rows, cols(sp_rows)))
        out.append(insert("smart_scripts", sm_rows, cols(sm_rows)))
        if cd_rows:
            out.append(insert("conditions", cd_rows, cols(cd_rows)))
    Path(a.out).write_text("\n".join(out) + "\n")
    rep = "\n".join(report) + "\n"
    if a.report:
        Path(a.report).write_text(rep)
    reasons = {}
    for l in report:
        if l.startswith("skip"):
            k = re.sub(r"\d+", "N", l.split("\t")[3])
            reasons[k] = reasons.get(k, 0) + 1
    print(f"ported {len(final)}, skipped {sum(reasons.values())}", file=sys.stderr)
    for k, v in sorted(reasons.items()):
        print(f"  {v}\t{k}", file=sys.stderr)


if __name__ == "__main__":
    main()
