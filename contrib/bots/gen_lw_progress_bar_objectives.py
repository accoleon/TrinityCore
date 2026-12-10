#!/usr/bin/env python3
"""Generate the world migration that ports LoreWalker's progress-bar quest objectives.

A progress-bar quest has one QUEST_OBJECTIVE_PROGRESS_BAR (Type 15) objective the client shows as the bar,
and hidden objectives flagged PART_OF_PROGRESS_BAR (0x40) whose counts times ProgressBarWeight add up to the
bar percent (Player::GetQuestSlotProgressBarPercent). LoreWalker has such a bar for quests where our world has
a plain objective nothing credits (e.g. a Type 0 objective on a friendly portal bunny), so the quest never
completes.

The core's layout (the one our sniffed progress-bar quests use) is: the bar at StorageIndex -1 (it stores no
counter, its value is the bar percent), each part on its own StorageIndex. LoreWalker's hand-made bars often
put the bar on a counter and several parts on one shared StorageIndex, which the core would read once per part
(the bar fills several times faster). So the port keeps LoreWalker's objective ids, ObjectIDs, Amounts,
Flags and weights and re-lays the storage: bar Order 0 StorageIndex -1, parts Order 1..n on StorageIndex
values above every one our quest already uses (a character's saved counters stay on their own objective).

A quest is ported when every rule holds (otherwise it is reported with the first failing rule):
  - our quest_template has the quest and our quest_objectives has no Type 15 objective for it;
  - LoreWalker has exactly one Type 15 objective, not itself flagged PART_OF_PROGRESS_BAR, whose ID is one of
    ours (the client knows the quest's objectives only from the server's query response, so the bar keeps an
    objective id of ours; the row's Type changes from ours);
  - each of our other objectives is in LoreWalker with the same ID and Type (nothing of ours is dropped);
  - LoreWalker's parts are either MONSTER (0) objectives on a creature of our creature_template with ids none of
    ours uses, or an ITEM (1) objective of ours with the same ID and ObjectID (LoreWalker re-flags it as a part and
    gives it a weight; it keeps its Order and StorageIndex, so a saved counter of a character stays valid) whose item
    has a loot source of ours (a gameobject_loot_template or creature_loot_template row). Every part has Amount > 0
    and ProgressBarWeight > 0, and Amount * weight summed over the parts reaches 100;
  - each MONSTER part's creature has a credit source of ours, and the entry of our objective that becomes the bar has
    none. A credit source is a creature with the entry as KillCredit1/2, a SmartAI action 33
    (SMART_ACTION_CALL_KILLEDMONSTER) naming it, a client spell with a kill-credit effect (90/134) on it that a
    SmartAI row (any action parameter), a gameobject template, a quest reward spell, an item effect, another
    spell's trigger, a creature addon aura or a C++ script names, a C++
    script under src/server/scripts naming it, or a killable spawn of it (a template with faction 35 or a
    not-selectable/non-attackable/immune-to-PC unit flag is not killable);
  - the new StorageIndex values stay below MAX_QUEST_COUNTS (24).

--lw-dir reads LoreWalker from exported `mysql -B` files (lw_quest_objectives_progress_bar.tsv and
lw_quest_template_expansion.tsv) instead of the docker database.

Usage:
  gen_lw_progress_bar_objectives.py --stack i1521 --out WORLD.sql [--report FILE.tsv] [--quest 66784 ...] [--lw-dir DIR]
Without --quest every eligible quest is ported; the report lists every quest LoreWalker has a bar for and our
world has none, with its expansion and the port decision.
"""
import argparse
import collections
import json
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from gen_lw_objective_gameobjects import REPO, TREE, insert, lw, ours, parse_file  # noqa: E402

PART_OF_PROGRESS_BAR = 0x40
MAX_QUEST_COUNTS = 24
NO_KILL_UNIT_FLAGS = 0x2 | 0x100 | 0x2000000
COLS = ["ID", "QuestID", "Type", "Order", "StorageIndex", "ObjectID", "Amount", "ConditionalAmount", "Flags",
        "Flags2", "ProgressBarWeight", "ParentObjectiveID", "Visible", "Description", "VerifiedBuild"]
# A LoreWalker Description can hold a raw line break, which would split its row in the batch output.
SEL = ", ".join("REPLACE(REPLACE(`Description`, CHAR(13), ''), CHAR(10), ' ') AS `Description`" if c == "Description"
                else "`%s`" % c for c in COLS)


def kill_credit_spell_targets():
    """creature entry -> the client spells with a kill-credit effect (90/134) on it."""
    sys.path.insert(0, str(REPO / "dev-tools/wowdb2"))
    from wowdb2.db2 import open_table
    table = open_table("SpellEffect")
    targets = collections.defaultdict(set)
    for effect in (90, 134):
        for row in table.find(Effect=effect):
            misc = row.get("EffectMiscValue1")
            if misc:
                targets[str(misc)].add(str(row.parent_id))
    return targets


def script_names(entry):
    return subprocess.run(["rg", "-q", "-w", entry, str(TREE / "src/server/scripts")]).returncode == 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report")
    ap.add_argument("--quest", action="append", default=[])
    ap.add_argument("--lw-dir", help="directory of exported LoreWalker TSVs (read instead of the docker database)")
    a = ap.parse_args()

    if a.lw_dir:
        lw_rows = sorted(parse_file(Path(a.lw_dir) / "lw_quest_objectives_progress_bar.tsv"),
                         key=lambda r: (int(r["QuestID"]), int(r["Order"]), int(r["ID"])))
    else:
        lw_rows = lw(f"SELECT {SEL} FROM quest_objectives WHERE QuestID IN "
                     f"(SELECT QuestID FROM quest_objectives WHERE Type = 15) ORDER BY QuestID, `Order`, ID")
    lq = collections.defaultdict(list)
    for r in lw_rows:
        lq[r["QuestID"]].append(r)
    qids = ", ".join(sorted(lq, key=int))
    oq = collections.defaultdict(list)
    for r in ours(a.stack, f"SELECT {SEL} FROM quest_objectives WHERE QuestID IN ({qids})"):
        oq[r["QuestID"]].append(r)
    if a.lw_dir:
        lw_exp = {r["ID"]: r["Expansion"] for r in parse_file(Path(a.lw_dir) / "lw_quest_template_expansion.tsv")}
    else:
        lw_exp = {r["ID"]: r["Expansion"] for r in lw(f"SELECT ID, Expansion FROM quest_template WHERE ID IN ({qids})")}
    our_q = {r["ID"]: r for r in ours(a.stack, f"SELECT ID, Expansion, LogTitle FROM quest_template WHERE ID IN ({qids})")}
    all_ids = {r["ID"] for r in ours(a.stack, f"SELECT ID FROM quest_objectives WHERE QuestID IN ({qids})")}
    cands = [q for q in sorted(lq, key=int) if not any(r["Type"] == "15" for r in oq.get(q, []))]

    entries = {r["ObjectID"] for q in cands for r in lq[q] + oq.get(q, []) if r["ObjectID"] not in ("0", None)}
    el = ", ".join(sorted(entries, key=int)) or "0"
    tpl = {r["entry"]: r for r in ours(a.stack, f"SELECT entry, faction, unit_flags FROM creature_template WHERE entry IN ({el})")}
    killcredit = {r["e"] for r in ours(a.stack, f"SELECT KillCredit1 AS e FROM creature_template WHERE KillCredit1 IN ({el}) "
                                                f"UNION SELECT KillCredit2 FROM creature_template WHERE KillCredit2 IN ({el})")}
    sai = {r["e"] for r in ours(a.stack, f"SELECT DISTINCT action_param1 AS e FROM smart_scripts WHERE action_type = 33 "
                                         f"AND action_param1 IN ({el})")}
    spawns = collections.defaultdict(list)
    for r in ours(a.stack, f"SELECT id, unit_flags FROM creature WHERE id IN ({el})"):
        spawns[r["id"]].append(r)
    spells = {e: ids for e, ids in kill_credit_spell_targets().items() if e in set(el.split(", "))}
    spell_ids = ", ".join(sorted({i for ids in spells.values() for i in ids}, key=int)) or "0"
    cast = set()
    id_list = [i for i in spell_ids.split(", ") if i != "0"]
    for k in range(0, len(id_list), 150):
        ids = ", ".join(id_list[k:k + 150])
        cast_sql = [f"SELECT DISTINCT {c} AS s FROM smart_scripts WHERE {c} IN ({ids})"
                    for c in ("action_param1", "action_param2", "action_param3", "action_param4", "action_param5",
                              "action_param6")]
        cast_sql += [f"SELECT DISTINCT Data{i} AS s FROM gameobject_template WHERE Data{i} IN ({ids})" for i in range(35)]
        cast_sql.append(f"SELECT DISTINCT RewardSpell AS s FROM quest_template WHERE RewardSpell IN ({ids})")
        cast.update(r["s"] for r in ours(a.stack, " UNION ".join(cast_sql)))
    for col, table in (("auras", "creature_template_addon"), ("auras", "creature_addon")):
        for r in ours(a.stack, f"SELECT {col} FROM {table} WHERE {col} IS NOT NULL AND {col} <> ''"):
            cast.update(i for i in r[col].split() if i in spell_ids.split(", "))
    cast.update(i for i in spell_ids.split(", ") if i != "0" and script_names(i))
    wanted = set(spell_ids.split(", "))
    sys.path.insert(0, str(REPO / "dev-tools/wowdb2"))
    from wowdb2.db2 import open_table
    for row in open_table("SpellEffect").records:  # a client spell that triggers it
        trig = str(row.get("EffectTriggerSpell"))
        if trig in wanted:
            cast.add(trig)
    for row in open_table("ItemEffect").records:  # an item that casts it
        if str(row.get("SpellID")) in wanted:
            cast.add(str(row.get("SpellID")))
    spells = {e: ids & cast for e, ids in spells.items() if ids & cast}
    items = ", ".join(sorted({r["ObjectID"] for q in cands for r in oq.get(q, []) if r["Type"] == "1"}, key=int)) or "0"
    item_loot = {r["Item"] for r in ours(a.stack, f"SELECT DISTINCT Item FROM gameobject_loot_template WHERE ItemType = 0 AND Item IN ({items}) "
                                                  f"UNION SELECT DISTINCT Item FROM creature_loot_template WHERE ItemType = 0 AND Item IN ({items})")}

    def credit_source(obj):
        e = obj["ObjectID"]
        if obj["Type"] != "0":
            return f"objective Type {obj['Type']} (only a MONSTER objective is checked for credit sources)"
        if e in killcredit:
            return f"creature {e} is another creature's KillCredit"
        if e in sai:
            return f"SmartAI action 33 credits creature {e}"
        if e in spells:
            return f"spell {', '.join(sorted(spells[e]))} (kill-credit effect on creature {e}) is cast by SmartAI, a gameobject, an item, a trigger spell, an addon aura or a C++ script"
        if script_names(e):
            return f"a C++ script names creature {e}"
        t = tpl.get(e)
        for s in spawns.get(e, []):
            if t is None:
                break
            flags = int(t["unit_flags"]) | int(s["unit_flags"] or 0)
            if t["faction"] != "35" and not flags & NO_KILL_UNIT_FLAGS:
                return f"creature {e} has a killable spawn"
        return None

    report, out_rows, out_bars, out_items = [], [], [], []
    for q in cands:
        l, o = lq[q], oq.get(q, [])
        exp = (our_q.get(q) or {}).get("Expansion", lw_exp.get(q, ""))
        title = (our_q.get(q) or {}).get("LogTitle", "")
        bars = [r for r in l if r["Type"] == "15"]
        parts = [r for r in l if r["Type"] != "15" and int(r["Flags"]) & PART_OF_PROGRESS_BAR]
        rest = [r for r in l if r["Type"] != "15" and not int(r["Flags"]) & PART_OF_PROGRESS_BAR]
        oids = {r["ID"]: r for r in o}
        reason = None
        if q not in our_q:
            reason = "our quest_template has no such quest"
        elif not o:
            reason = "our quest_objectives has no objective for the quest (nothing client-known to keep)"
        elif len(bars) != 1 or int(bars[0]["Flags"]) & PART_OF_PROGRESS_BAR:
            reason = f"LoreWalker has {len(bars)} progress-bar objectives"
        elif bars[0]["ID"] not in oids:
            reason = f"LoreWalker's bar {bars[0]['ID']} is not one of our objective ids"
        elif a.quest and q not in a.quest:
            reason = "not requested (--quest)"
        if reason is None:
            bar = bars[0]
            lmap = {r["ID"]: r for r in l}
            for oid, r in oids.items():
                if oid == bar["ID"]:
                    continue
                if oid in lmap and lmap[oid]["Type"] == r["Type"] == "1" and lmap[oid]["ObjectID"] == r["ObjectID"]:
                    continue  # an ITEM objective of ours LoreWalker re-flags as a part (checked with the parts)
                if oid not in lmap or lmap[oid]["Type"] != r["Type"] or int(lmap[oid]["Flags"]) & PART_OF_PROGRESS_BAR:
                    reason = f"our objective {oid} is not in LoreWalker with the same Type (LoreWalker re-authored the quest)"
                    break
            if reason is None and not parts:
                reason = "LoreWalker's bar has no PART_OF_PROGRESS_BAR objective"
            if reason is None:
                for p in parts:
                    if p["ID"] in oids and oids[p["ID"]]["Type"] == "1" and p["Type"] == "1":
                        if p["ObjectID"] != oids[p["ID"]]["ObjectID"]:
                            reason = f"part {p['ID']} names item {p['ObjectID']}, ours item {oids[p['ID']]['ObjectID']}"
                        elif int(oids[p["ID"]]["Amount"]) <= 0 or float(p["ProgressBarWeight"]) <= 0:
                            reason = f"part {p['ID']} has Amount {oids[p['ID']]['Amount']} weight {p['ProgressBarWeight']}"
                        elif p["ObjectID"] not in item_loot:
                            reason = f"part {p['ID']} item {p['ObjectID']} has no loot source of ours"
                    elif p["ID"] in all_ids:
                        reason = f"part {p['ID']} reuses an objective id of ours"
                    elif p["Type"] != "0":
                        reason = f"part {p['ID']} is Type {p['Type']}, not MONSTER"
                    elif p["ObjectID"] not in tpl:
                        reason = f"part {p['ID']} creature {p['ObjectID']} is not in our creature_template"
                    elif int(p["Amount"]) <= 0 or float(p["ProgressBarWeight"]) <= 0:
                        reason = f"part {p['ID']} has Amount {p['Amount']} weight {p['ProgressBarWeight']}"
                    elif not credit_source(p):
                        reason = f"part {p['ID']} creature {p['ObjectID']} has no credit source of ours"
                    if reason:
                        break
            if reason is None and sum(int(oids[p["ID"]]["Amount"] if p["ID"] in oids else p["Amount"])
                                      * float(p["ProgressBarWeight"]) for p in parts) < 100:
                reason = "the parts' Amount * weight sum stays below 100 (the bar never fills)"
            if reason is None:
                src = credit_source(oids[bar["ID"]])
                if src:
                    reason = f"our objective {bar['ID']} already has a credit source: {src}"
            if reason is None:
                used = [int(r["StorageIndex"]) for r in o]
                base = max(used + [-1]) + 1
                new_parts = [p for p in parts if p["ID"] not in oids]
                if base + len(new_parts) > MAX_QUEST_COUNTS:
                    reason = f"StorageIndex {base + len(new_parts) - 1} would exceed MAX_QUEST_COUNTS"
        if reason:
            report.append(f"skip\t{q}\t{exp}\t{title}\t{reason}")
            continue
        out_bars.append(dict(bar, Order="0", StorageIndex="-1"))
        for p in sorted(parts, key=lambda r: int(r["ID"])):
            if p["ID"] in oids:
                out_items.append(p)
        for i, p in enumerate(r for r in sorted(parts, key=lambda r: int(r["ID"])) if r["ID"] not in oids):
            out_rows.append(dict(p, Order=str(i + 1), StorageIndex=str(base + i)))
        report.append(f"port\t{q}\t{exp}\t{title}\tbar {bar['ID']} (ours Type {oids[bar['ID']]['Type']} object "
                      f"{oids[bar['ID']]['ObjectID']}) + parts " + ", ".join(
                          f"{p['ID']}:{'item ' if p['ID'] in oids else ''}{p['ObjectID']}x"
                          f"{oids[p['ID']]['Amount'] if p['ID'] in oids else p['Amount']}@{p['ProgressBarWeight']}"
                          for p in parts))

    out = ["-- Progress-bar quest objectives ported from LoreWalker, re-laid to the core's storage layout (bar at",
           "-- StorageIndex -1, one StorageIndex per part). Generated by contrib/bots/gen_lw_progress_bar_objectives.py.", ""]
    for b in out_bars:
        out.append("UPDATE `quest_objectives` SET `Type` = 15, `Order` = 0, `StorageIndex` = -1, `ObjectID` = 0, "
                   "`Amount` = 1, `Flags` = %s WHERE `ID` = %s AND `QuestID` = %s;" % (b["Flags"], b["ID"], b["QuestID"]))
    for p in out_items:
        out.append("UPDATE `quest_objectives` SET `Flags` = %s, `ProgressBarWeight` = %s WHERE `ID` = %s AND `QuestID` = %s;"
                   % (p["Flags"], p["ProgressBarWeight"], p["ID"], p["QuestID"]))
    if out_rows:
        out.append("DELETE FROM `quest_objectives` WHERE `ID` IN (%s);" % ", ".join(r["ID"] for r in out_rows))
        out.append(insert("quest_objectives", out_rows, COLS))
    Path(a.out).write_text("\n".join(out) + "\n")
    if a.report:
        Path(a.report).write_text("action\tquest\texpansion\ttitle\tdetail\n" + "\n".join(report) + "\n")
    counts = collections.Counter()
    for line in report:
        act, _, exp, _, detail = line.split("\t")
        key = detail.split(":")[0] if act == "skip" else "port"
        for pre in ("part ", "our objective ", "LoreWalker's bar ", "LoreWalker has "):
            if key.startswith(pre):
                key = pre + "..." + (" " + key.split(" ", 3)[-1] if pre in ("part ", "our objective ") else "")
        counts[(act, key)] += 1
    by_exp = collections.Counter((line.split("\t")[0], line.split("\t")[2]) for line in report)
    print(f"{len(cands)} quests with a LoreWalker bar and none of ours; ported {len(out_bars)} "
          f"({len(out_rows)} new part objectives, {len(out_items)} existing item objectives re-flagged)", file=sys.stderr)
    for (act, key), n in sorted(counts.items(), key=lambda kv: -kv[1]):
        print(f"  {n}\t{act}\t{key}", file=sys.stderr)
    print("  by expansion (action, expansion): " + ", ".join(f"{k[0]} {k[1]}={v}" for k, v in sorted(by_exp.items())),
          file=sys.stderr)


if __name__ == "__main__":
    main()
