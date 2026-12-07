#!/usr/bin/env python3
"""Generate the world migration that gives our ITEM quest objectives the credit
LoreWalker scripts for them.

LoreWalker rewrites some ITEM objectives (quest_objectives Type 1) as MONSTER
objectives (Type 0) on a custom credit creature (ObjectID >= 9000000) and gives
that credit from SmartAI rows (action 33 / 153, or 15) on the creature, object
or areatrigger a player interacts with. Our objective stays an ITEM objective:
for each such objective whose item has no source in our world DB, every
LoreWalker row crediting the custom entry is emitted on the same source as
SMART_ACTION_ADD_ITEM (56, param1 = our objective's item, param2 = 1) on the
same event and target, keeping the source's own rows. The source gets
AIName 'SmartAI' and, for a gossip hello row, the gossip npcflag. LoreWalker's
SMART_EVENT conditions of the row are copied, and the row runs only while the
quest is incomplete in the invoker's log (CONDITION_QUESTSTATE).

Skipped, with the reason in the report: the source is not in our DB (or is an
areatrigger / guid-keyed / timed-action-list source), the source has a C++
script, the item has a source in our DB (loot, vendor, SmartAI add item, a
create-item spell something casts, a quest start item, a C++ mention), the row
is part of a link chain, a second LoreWalker row of the same event giving the
same item on the same source, a gossip select row whose option our DB lacks, or our
DB has a row in the generated id range.

Usage:
  gen_lw_item_objective_credit.py --stack i1517 --out FILE.sql --report FILE.tsv
"""
import argparse
import re
import subprocess
from collections import defaultdict
from pathlib import Path

REPO = Path("/home/accoleon/wowmidnight")
CUSTOM_MIN = 9000000
ID_BASE = 9500          # generated smart_scripts ids per source: ID_BASE .. ID_LAST
ID_LAST = 9599
CREDIT_ACTIONS = ("33", "153", "15")
GOSSIP_HELLO = "64"
GOSSIP_SELECT = "62"
NPCFLAG_GOSSIP = 1
CONDITION_QUESTSTATE = 47
QUEST_STATUS_INCOMPLETE = 3
CAST_ACTIONS = (11, 85, 86, 134)
LOOT_TABLES = ("creature", "gameobject", "item", "pickpocketing", "skinning", "fishing", "spell", "reference",
               "disenchant", "milling", "prospecting", "mail")
SMART_COLS = ("entryorguid,source_type,id,link,Difficulties,event_type,event_phase_mask,event_chance,event_flags,"
              "event_param1,event_param2,event_param3,event_param4,event_param5,event_param_string,"
              "action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,"
              "action_param7,action_param_string,target_type,target_param1,target_param2,target_param3,target_param4,"
              "target_param_string,target_x,target_y,target_z,target_o,comment").split(",")
COND_COLS = ("SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,"
             "ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,ConditionStringValue1,NegativeCondition,"
             "ErrorType,ErrorTextId,ScriptName,Comment").split(",")


def unesc(v):
    if v == "NULL":
        return None
    return v.replace("\\t", "\t").replace("\\n", "\n").replace("\\\\", "\\")


def rows(out):
    lines = [l for l in out.splitlines() if l and not l.startswith("mysql: [Warning]")]
    if not lines:
        return []
    head = lines[0].split("\t")
    return [dict(zip(head, map(unesc, l.split("\t")))) for l in lines[1:]]


def lw(sql):
    return rows(subprocess.run(
        ["docker", "exec", "lw1215-mysql", "sh", "-c", 'mysql -uroot -p"$MYSQL_ROOT_PASSWORD" world -B -e "$0"', sql],
        check=True, capture_output=True, text=True, errors="replace").stdout)


def ours(stack, sql):
    return rows(subprocess.run([str(REPO / "tools/observe/observe"), stack, "db", "--database", "world", sql],
                               check=True, capture_output=True, text=True, errors="replace").stdout)


def wowdb2(*args):
    return subprocess.run([str(REPO / "dev-tools/wowdb2/bin/wowdb2"), *args],
                          check=True, capture_output=True, text=True).stdout


def lit(v):
    if v is None:
        return "NULL"
    try:
        float(v)
        return v
    except ValueError:
        return "'" + v.replace("\\", "\\\\").replace("'", "''") + "'"


def insert(table, rs, cols):
    head = "INSERT INTO `%s` (%s) VALUES\n" % (table, ", ".join("`%s`" % c for c in cols))
    return head + ",\n".join("(" + ", ".join(lit(r[c]) for c in cols) + ")" for r in rs) + ";"


def in_list(values):
    return ",".join(sorted(set(values), key=int)) or "0"


def create_spells(item):
    """The spells whose DB2 effect 24 (create item) makes the item."""
    spells = set()
    for line in wowdb2("find", "SpellEffect", "--where", f"EffectItemType={item}").splitlines():
        m = re.match(r"(\d+) .*Effect=24\b", line)
        if m:
            for l in wowdb2("get", "SpellEffect", "--id", m.group(1)).splitlines():
                if l.startswith("_parent_id"):
                    spells.add(l.split()[1])
    return spells


def item_sources(stack, tree, items):
    """item -> the first source our DB (or C++) has for it."""
    found = {}
    il = in_list(items)

    def mark(item, why):
        found.setdefault(item, why)

    for t in LOOT_TABLES:
        for r in ours(stack, f"SELECT DISTINCT Item FROM {t}_loot_template WHERE ItemType = 0 AND Item IN ({il})"):
            mark(r["Item"], f"{t}_loot_template")
    for r in ours(stack, f"SELECT DISTINCT item FROM npc_vendor WHERE item IN ({il})"):
        mark(r["item"], "npc_vendor")
    for r in ours(stack, f"SELECT DISTINCT action_param1 FROM smart_scripts WHERE action_type = 56 AND action_param1 IN ({il})"
                         f" AND NOT (source_type = 0 AND id BETWEEN {ID_BASE} AND {ID_LAST})"):
        mark(r["action_param1"], "smart_scripts add item")
    for r in ours(stack, f"SELECT DISTINCT StartItem FROM quest_template WHERE StartItem IN ({il})"):
        mark(r["StartItem"], "quest_template StartItem")
    spell_of = {}
    for item in items:
        if item in found:
            continue
        for s in create_spells(item):
            spell_of.setdefault(s, set()).add(item)
    if spell_of:
        sl = in_list(spell_of)
        cast = set()
        for r in ours(stack, f"SELECT DISTINCT action_param1 s FROM smart_scripts WHERE action_type IN "
                             f"({','.join(map(str, CAST_ACTIONS))}) AND action_param1 IN ({sl})"):
            cast.add(r["s"])
        for r in ours(stack, f"SELECT DISTINCT spell_id s FROM npc_spellclick_spells WHERE spell_id IN ({sl})"):
            cast.add(r["s"])
        for r in ours(stack, f"SELECT DISTINCT ABS(spell_id) s FROM spell_script_names WHERE ABS(spell_id) IN ({sl})"):
            cast.add(r["s"])
        for s in spell_of:
            if s not in cast and "match(es)" in (o := wowdb2("find", "ItemEffect", "--where", f"SpellID={s}")) \
                    and not o.startswith("0 match"):
                cast.add(s)
        for s in cast:
            for item in spell_of[s]:
                mark(item, f"create-item spell {s} is cast by our data")
    rest = [i for i in items if i not in found]
    if rest:
        pat = r"\b(" + "|".join(rest) + r")\b"
        p = subprocess.run(["rg", "-oh", "-w", pat, str(tree / "src/server/scripts"), "--glob", "*.cpp"],
                           capture_output=True, text=True)
        for i in set(p.stdout.split()):
            mark(i, "named in a C++ script")
    return found


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report", required=True)
    ap.add_argument("--tree", default=None)
    a = ap.parse_args()
    tree = Path(a.tree) if a.tree else Path(__file__).resolve().parents[2]

    lw_objs = {r["ID"]: r for r in lw(f"SELECT ID, QuestID, ObjectID FROM quest_objectives "
                                      f"WHERE Type = 0 AND ObjectID >= {CUSTOM_MIN}")}
    our_objs = {r["ID"]: r for r in ours(a.stack, f"SELECT ID, QuestID, ObjectID FROM quest_objectives "
                                                  f"WHERE Type = 1 AND ID IN ({in_list(lw_objs)})")}
    cand = {oid: (lw_objs[oid]["ObjectID"], o["ObjectID"], o["QuestID"]) for oid, o in our_objs.items()}
    credit_rows = defaultdict(list)
    for r in lw(f"SELECT * FROM smart_scripts WHERE action_type IN ({','.join(CREDIT_ACTIONS)}) "
                f"AND action_param1 IN ({in_list(c[0] for c in cand.values())})"):
        credit_rows[r["action_param1"]].append(r)
    lw_conds = defaultdict(list)
    for c in lw("SELECT * FROM conditions WHERE SourceTypeOrReferenceId = 22"):
        lw_conds[(c["SourceEntry"], c["SourceId"], c["SourceGroup"])].append(c)
    lw_links = defaultdict(set)     # (entryorguid, source_type) -> ids that are a link target
    for r in lw("SELECT entryorguid, source_type, link FROM smart_scripts WHERE link <> 0"):
        lw_links[(r["entryorguid"], r["source_type"])].add(r["link"])
    lw_tmpl = {r["entry"]: r for r in lw(f"SELECT entry, npcflag FROM creature_template WHERE entry IN "
                                         f"({in_list(r['entryorguid'] for rs in credit_rows.values() for r in rs if int(r['entryorguid']) > 0)})")}

    sources = item_sources(a.stack, tree, sorted({c[1] for c in cand.values()}, key=int))
    src_entries = in_list(r["entryorguid"] for rs in credit_rows.values() for r in rs
                          if r["source_type"] == "0" and int(r["entryorguid"]) > 0)
    our_tmpl = {r["entry"]: r for r in ours(a.stack, f"SELECT entry, name, npcflag, AIName, ScriptName FROM creature_template "
                                                     f"WHERE entry IN ({src_entries})")}
    our_ids = defaultdict(list)
    for r in ours(a.stack, f"SELECT entryorguid, id, action_type, action_param1 FROM smart_scripts WHERE source_type = 0 "
                           f"AND entryorguid IN ({src_entries})"):
        our_ids[r["entryorguid"]].append(r)
    our_gossip = {(r["MenuID"], r["OptionID"]) for r in ours(a.stack, "SELECT MenuID, OptionID FROM gossip_menu_option")}

    report, emit, conds, ai, flags = [], [], [], set(), set()
    nxt = defaultdict(lambda: ID_BASE)
    seen = set()

    def skip(oid, why, extra=""):
        custom, item, quest = cand[oid]
        report.append(("skip", why, quest, oid, item, custom, extra))

    for oid in sorted(cand, key=int):
        custom, item, quest = cand[oid]
        if item in sources:
            skip(oid, "item_has_source", sources[item])
            continue
        rs = credit_rows.get(custom, [])
        if not rs:
            skip(oid, "no_lorewalker_credit_row")
            continue
        for r in rs:
            src, st = r["entryorguid"], r["source_type"]
            where = f"source_type {st} entryorguid {src} id {r['id']} event {r['event_type']} action {r['action_type']}"
            if st != "0":
                skip(oid, "source_not_a_creature", where)
                continue
            if int(src) < 0:
                skip(oid, "source_guid_keyed", where)
                continue
            t = our_tmpl.get(src)
            if not t:
                skip(oid, "source_missing", where)
                continue
            if t["ScriptName"]:
                skip(oid, "source_has_cpp_script", where + f" ScriptName {t['ScriptName']}")
                continue
            if r["link"] != "0" or r["id"] in lw_links[(src, st)]:
                skip(oid, "linked_chain", where)
                continue
            if r["event_type"] == GOSSIP_SELECT and (r["event_param1"], r["event_param2"]) not in our_gossip:
                skip(oid, "gossip_option_missing", where)
                continue
            key = (src, r["event_type"], r["event_phase_mask"], r["event_flags"], r["event_param1"], r["event_param2"],
                   r["event_param3"], r["event_param4"], r["event_param5"], r["target_type"], item)
            if key in seen and not lw_conds.get((src, st, str(int(r["id"]) + 1))):
                skip(oid, "duplicate_lorewalker_row", where)
                continue
            seen.add(key)
            mine = [x for x in our_ids[src] if ID_BASE <= int(x["id"]) <= ID_LAST and x["action_type"] != "56"]
            if mine:
                skip(oid, "id_range_taken", where)
                continue
            nid = nxt[src]
            nxt[src] += 1
            if nid > ID_LAST:
                skip(oid, "id_range_full", where)
                continue
            row = {c: r.get(c) for c in SMART_COLS}
            row.update(id=str(nid), link="0", action_type="56", action_param1=item, action_param2="1",
                       action_param3="0", action_param4="0", action_param5="0", action_param6="0", action_param7="0",
                       action_param_string=None,
                       comment=f"{t['name']} - {'On gossip hello' if r['event_type'] == GOSSIP_HELLO else 'On event ' + r['event_type']}"
                               f" - Add item {item} (objective {oid} of quest {quest}; LoreWalker credit {custom})")
            emit.append(row)
            else_groups = set()
            for c in lw_conds.get((src, st, str(int(r["id"]) + 1)), []):
                c2 = {k: c.get(k) for k in COND_COLS}
                c2.update(SourceGroup=str(nid + 1))
                if c2["ConditionStringValue1"] is None:
                    c2["ConditionStringValue1"] = ""
                conds.append(c2)
                else_groups.add(c2["ElseGroup"])
            # The item is given only while the quest is in the log, incomplete (a kill credit without the quest gives
            # nothing; an item would stay in the bags): one CONDITION_QUESTSTATE row in each else group.
            for eg in sorted(else_groups or {"0"}, key=int):
                conds.append(dict(SourceTypeOrReferenceId="22", SourceGroup=str(nid + 1), SourceEntry=src, SourceId="0",
                                  ElseGroup=eg, ConditionTypeOrReference=str(CONDITION_QUESTSTATE), ConditionTarget="0",
                                  ConditionValue1=quest, ConditionValue2=str(1 << QUEST_STATUS_INCOMPLETE),
                                  ConditionValue3="0", ConditionStringValue1="", NegativeCondition="0", ErrorType="0",
                                  ErrorTextId="0", ScriptName="",
                                  Comment=f"{t['name']} id {nid}: add item {item} only while quest {quest} is incomplete"))
            if t["AIName"] != "SmartAI":
                ai.add(src)
            if r["event_type"] in (GOSSIP_HELLO, GOSSIP_SELECT) and not (int(t["npcflag"]) & NPCFLAG_GOSSIP):
                lwf = int(lw_tmpl.get(src, {}).get("npcflag") or 0)
                if lwf & NPCFLAG_GOSSIP:
                    flags.add(src)
            report.append(("add", f"event_{r['event_type']}", quest, oid, item, custom,
                           f"creature {src} '{t['name']}' id {nid}" + (" +SmartAI" if src in ai else "")
                           + (" +gossip_flag" if src in flags else "")))

    srcs = in_list(r["entryorguid"] for r in emit)
    out = [
        "-- ITEM quest objectives whose credit LoreWalker gives from a SmartAI row on a custom credit creature: the same",
        "-- event on the same source adds the objective's item (SMART_ACTION_ADD_ITEM). Generated by",
        "-- contrib/bots/gen_lw_item_objective_credit.py.",
        "",
        f"DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceEntry` IN ({srcs})"
        f" AND `SourceGroup` BETWEEN {ID_BASE + 1} AND {ID_LAST + 1};",
        f"DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN ({srcs}) AND `id` BETWEEN {ID_BASE} AND {ID_LAST};",
    ]
    if emit:
        out.append(insert("smart_scripts", emit, SMART_COLS))
    if conds:
        out.append(insert("conditions", conds, COND_COLS))
    if ai:
        out.append(f"UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN ({in_list(ai)}) AND `ScriptName` = '';")
    if flags:
        fl = in_list(flags)
        out.append(f"UPDATE `creature_template` SET `npcflag` = `npcflag` | {NPCFLAG_GOSSIP} WHERE `entry` IN ({fl});")
        out.append(f"UPDATE `creature` SET `npcflag` = `npcflag` | {NPCFLAG_GOSSIP} WHERE `id` IN ({fl}) AND `npcflag` IS NOT NULL;")
    Path(a.out).write_text("\n".join(out) + "\n")

    with open(a.report, "w") as f:
        f.write("result\treason\tquest\tobjective\titem\tlorewalker_credit\tdetail\n")
        for t in sorted(report, key=lambda t: (t[0], t[1], int(t[2]), int(t[3]))):
            f.write("\t".join(t) + "\n")
    added = {t[3] for t in report if t[0] == "add"}
    reasons = defaultdict(int)
    for t in report:
        if t[0] == "skip":
            reasons[t[1]] += 1
    print(f"candidates {len(cand)} objectives; ported rows {len(emit)} for {len(added)} objectives "
          f"(SmartAI set on {len(ai)}, gossip flag on {len(flags)}, conditions {len(conds)}); skipped rows/objectives:")
    for k, v in sorted(reasons.items()):
        print(f"  {v}\t{k}")


if __name__ == "__main__":
    main()
