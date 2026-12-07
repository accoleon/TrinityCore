#!/usr/bin/env python3
"""Generate the world migration that ports LoreWalker's creature drops of quest-objective items.

An ITEM quest objective (quest_objectives Type 1) whose item nothing in our world DB supplies ends the bot's
guide step in `no_drop_source`. For every such item, every LoreWalker creature_loot_template row of the item
(ItemType 0) is ported onto the creatures that use that loot id in LoreWalker:
  - LoreWalker loot Entry -> the creatures whose LoreWalker creature_template_difficulty.LootID is that Entry
    -> our creature_template_difficulty row of the same creature for each difficulty the creature uses (its
    spawns' spawnDifficulties, the Difficulty.db2 fallback chain when we have no row for one; every row we have
    when we spawn none) -> our LootID of that row;
  - our LootID 0: the row's LootID is set to the creature entry (guarded on LootID = 0) and the rows go there;
  - Chance, QuestRequired, MinCount, MaxCount and GroupId are LoreWalker's, LootMode 1; a GroupId that one of
    our rows of the target loot id already uses becomes 0; one row per (target loot id, item), the highest
    LoreWalker Chance wins.
An item with an Item.db2 row but no ItemSparse row (the core skips its loot rows as "item does not exist") gets an
item_sparse hotfix clone of a quest item prototype, as gen_lw_quest_chests.py does. An item with neither row gets an
`item` hotfix row too (ClassID 12 Quest, the prototype's Item.db2 fields): ObjectMgr::LoadItemTemplates builds an
ItemTemplate only for an ItemSparse record whose Item record exists. Each clone's hotfix_data push carries one row
per cloned table (ItemSparse, and Item where cloned), Status 1, so a client is sent the records.
Our existing rows are never touched: the migration deletes only (Entry, ItemType 0, Item) pairs it inserts, and
those pairs have no row of ours (the item has no source).

A source of the item in our DB (the same checks as gen_lw_item_objective_credit.py): any *_loot_template row
(our rows carrying COMMENT are this generator's own and do not count), npc_vendor, SmartAI add item, a quest
StartItem, a create-item spell something casts (SmartAI, spellclick, spell_script_names, an item use effect),
an item id named in a C++ script.

Skipped, with the reason in the report: the item has a source in our DB; LoreWalker has no creature loot row of
the item (its gameobject loot entries are named); no LoreWalker creature uses the loot id; the creature is not
in our creature_template; no creature_template_difficulty row of ours resolves for a difficulty the creature
uses.

Usage:
  gen_lw_quest_item_creature_loot.py --stack i1526 --out WORLD.sql --hotfix-out HOTFIXES.sql --report FILE.tsv
"""
import argparse
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

REPO = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(REPO / "dev-tools/wowdb2"))
from wowdb2.db2 import open_table  # noqa: E402

COMMENT = "LoreWalker quest item drop (gen_lw_quest_item_creature_loot.py)"
HOTFIX_BASE = 1526001   # hotfix_data push ids of the clones: HOTFIX_BASE .. HOTFIX_LAST
HOTFIX_LAST = 1527999
PROTO_ITEM = 265695
ITEM_COLS = ("ClassID", "SubclassID", "Material", "InventoryType", "SheatheType", "SoundOverrideSubclassID",
             "IconFileDataID", "ItemGroupSoundsID", "ContentTuningID", "ModifiedCraftingReagentItemID", "Unknown1200",
             "CraftingQualityID", "ItemSquishEraID", "RecraftReagentCountPercentage", "OrderSource")
SPARSE_BUILD = 69497
CAST_ACTIONS = (11, 85, 86, 134)
LOOT_TABLES = ("creature", "gameobject", "item", "pickpocketing", "skinning", "fishing", "spell", "reference",
               "disenchant", "milling", "prospecting", "mail")
CHUNK = 2000
EXPANSIONS = {0: "Classic", 1: "TBC", 2: "WotLK", 3: "Cataclysm", 4: "MoP", 5: "WoD", 6: "Legion", 7: "BfA",
              8: "Shadowlands", 9: "Dragonflight", 10: "The War Within", 11: "Midnight", 99: "no quest_template row"}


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


def lw1(sql):
    return parse(subprocess.run(
        ["docker", "exec", "lw1215-mysql", "sh", "-c", 'mysql -uroot -p"$MYSQL_ROOT_PASSWORD" world -B -e "$0"', sql],
        check=True, capture_output=True, text=True, errors="replace").stdout)


def ours1(stack, sql):
    return parse(subprocess.run([str(REPO / "tools/observe/observe"), stack, "db", "--database", "world", sql],
                                check=True, capture_output=True, text=True, errors="replace").stdout)


def chunked(run, sql, values):
    """`sql` with `{ids}` filled by chunks of the values (a command-line argument is limited to 128 KiB)."""
    vals = sorted(set(values), key=int)
    out = []
    for i in range(0, len(vals), CHUNK):
        out += run(sql.format(ids=",".join(vals[i:i + CHUNK])))
    return out


def lw(sql, values):
    return chunked(lw1, sql, values)


def ours(stack, sql, values=None):
    return ours1(stack, sql) if values is None else chunked(lambda s: ours1(stack, s), sql, values)


def item_sources(stack, tree, items):
    """item -> the first source our DB (or C++) has for it."""
    found = {}

    def mark(item, why):
        found.setdefault(item, why)

    for t in LOOT_TABLES:
        own = " AND IFNULL(Comment, '') <> '%s'" % COMMENT if t == "creature" else ""
        for r in ours(stack, f"SELECT DISTINCT Item FROM {t}_loot_template WHERE ItemType = 0 AND Item IN ({{ids}}){own}",
                      items):
            mark(r["Item"], f"{t}_loot_template")
    for r in ours(stack, "SELECT DISTINCT item FROM npc_vendor WHERE item IN ({ids})", items):
        mark(r["item"], "npc_vendor")
    for r in ours(stack, "SELECT DISTINCT action_param1 FROM smart_scripts WHERE action_type = 56 AND action_param1 IN ({ids})",
                  items):
        mark(r["action_param1"], "smart_scripts add item")
    for r in ours(stack, "SELECT DISTINCT StartItem FROM quest_template WHERE StartItem IN ({ids})", items):
        mark(r["StartItem"], "quest_template StartItem")

    want = {int(i) for i in items if i not in found}
    spell_of = defaultdict(set)
    for e in open_table("SpellEffect").find(Effect=24):
        if e.get("EffectItemType") in want:
            spell_of[str(e.parent_id)].add(str(e.get("EffectItemType")))
    if spell_of:
        cast = set()
        acts = ",".join(map(str, CAST_ACTIONS))
        for r in ours(stack, f"SELECT DISTINCT action_param1 s FROM smart_scripts WHERE action_type IN ({acts}) "
                             "AND action_param1 IN ({ids})", spell_of):
            cast.add(r["s"])
        for r in ours(stack, "SELECT DISTINCT spell_id s FROM npc_spellclick_spells WHERE spell_id IN ({ids})", spell_of):
            cast.add(r["s"])
        for r in ours(stack, "SELECT DISTINCT ABS(spell_id) s FROM spell_script_names WHERE ABS(spell_id) IN ({ids})",
                      spell_of):
            cast.add(r["s"])
        item_spells = {str(e.get("SpellID")) for e in open_table("ItemEffect").records}
        cast |= item_spells & set(spell_of)
        for s in sorted(cast, key=int):
            for item in spell_of.get(s, ()):
                mark(item, f"create-item spell {s} is cast by our data")
    rest = [i for i in items if i not in found]
    if rest:
        p = subprocess.run(["rg", "-ohwF", "-f", "-", str(tree / "src/server/scripts"), "--glob", "*.cpp"],
                           input="\n".join(rest) + "\n", capture_output=True, text=True)
        for i in set(p.stdout.split()) & set(rest):
            mark(i, "named in a C++ script")
    return found


def lit(v):
    if v is None:
        return "NULL"
    try:
        float(v)
        return v
    except ValueError:
        return "'" + v.replace("\\", "\\\\").replace("'", "''") + "'"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report", required=True)
    ap.add_argument("--hotfix-out", required=True)
    ap.add_argument("--tree", default=None)
    a = ap.parse_args()
    tree = Path(a.tree) if a.tree else Path(__file__).resolve().parents[2]

    # objective item -> (lowest quest expansion, quests)
    obj = {}
    for r in ours(a.stack, "SELECT o.ObjectID item, o.QuestID quest, IFNULL(q.Expansion, -1) exp FROM quest_objectives o "
                           "LEFT JOIN quest_template q ON q.ID = o.QuestID WHERE o.Type = 1 AND o.ObjectID > 0"):
        e, qs = obj.get(r["item"], (99, []))
        obj[r["item"]] = (min(e, int(r["exp"])) if int(r["exp"]) >= 0 else e, qs + [r["quest"]])
    sources = item_sources(a.stack, tree, list(obj))
    cand = sorted((i for i in obj if i not in sources), key=int)
    # The core loads a loot row only for an item with an ItemSparse row (DB2 or hotfix); any other row is
    # "item does not exist - skipped" and leaves the loot id empty.
    # An item with an Item.db2 row but none in ItemSparse gets an item_sparse hotfix clone (this generator's own
    # clones, keyed by its hotfix_data range, do not count as known).
    sparse_db2, item_db2 = open_table("ItemSparse"), open_table("Item")
    sparse_hash, item_hash = sparse_db2.header["table_hash"], item_db2.header["table_hash"]

    def hotfix_ids(table):
        return {r["ID"] for r in parse(subprocess.run(
            [str(REPO / "tools/observe/observe"), a.stack, "db", "--database", "hotfixes",
             f"SELECT DISTINCT ID FROM `{table}` WHERE ID NOT IN (SELECT RecordId FROM hotfix_data "
             f"WHERE Id BETWEEN {HOTFIX_BASE} AND {HOTFIX_LAST})"],
            check=True, capture_output=True, text=True).stdout)}

    # by_id holds the copy-table records too (Item.db2 materialises most of its ids as copies of another record).
    known = {str(i) for i in sparse_db2.by_id} | hotfix_ids("item_sparse")
    item_rows = {str(i) for i in item_db2.by_id} | hotfix_ids("item")
    proto = item_db2.by_id[PROTO_ITEM]
    names = {}
    for r in ours(a.stack, "SELECT ObjectID, Description FROM quest_objectives WHERE Type = 1 AND Description <> '' "
                           "AND ObjectID IN ({ids})", [i for i in obj if i not in known]):
        names.setdefault(r["ObjectID"], r["Description"])

    lw_loot = defaultdict(list)     # item -> LoreWalker creature loot rows
    for r in lw("SELECT Entry, Item, Chance, QuestRequired, GroupId, MinCount, MaxCount FROM creature_loot_template "
                "WHERE ItemType = 0 AND Item IN ({ids})", cand):
        lw_loot[r["Item"]].append(r)
    lw_go = defaultdict(set)
    for r in lw("SELECT Entry, Item FROM gameobject_loot_template WHERE ItemType = 0 AND Item IN ({ids})",
                [i for i in cand if i not in lw_loot]):
        lw_go[r["Item"]].add(r["Entry"])
    lw_users = defaultdict(set)     # LoreWalker loot id -> creature entries
    for r in lw("SELECT DISTINCT Entry, LootID FROM creature_template_difficulty WHERE LootID IN ({ids})",
                {r["Entry"] for rs in lw_loot.values() for r in rs}):
        lw_users[r["LootID"]].add(r["Entry"])
    creatures = {c for cs in lw_users.values() for c in cs}
    our_tpl = {r["entry"]: r["name"] for r in ours(a.stack, "SELECT entry, name FROM creature_template WHERE entry IN ({ids})",
                                                   creatures)}
    our_diff = defaultdict(dict)    # creature -> difficulty -> LootID
    for r in ours(a.stack, "SELECT Entry, DifficultyID, LootID FROM creature_template_difficulty WHERE Entry IN ({ids})",
                  creatures):
        our_diff[r["Entry"]][int(r["DifficultyID"])] = r["LootID"]
    spawn_diff = defaultdict(set)
    spawns = defaultdict(int)
    for r in ours(a.stack, "SELECT id, spawnDifficulties d, COUNT(*) n FROM creature WHERE id IN ({ids}) GROUP BY id, d",
                  creatures):
        spawns[r["id"]] += int(r["n"])
        for d in (r["d"] or "0").replace(" ", "").split(","):
            if d != "":
                spawn_diff[r["id"]].add(int(d))
    # A creature entry used as its own loot id with no row of ours but this generator's is reported as LootID 0.
    has_rows = {r["Entry"] for r in ours(a.stack, "SELECT DISTINCT Entry FROM creature_loot_template WHERE Entry IN ({ids})"
                                                  f" AND IFNULL(Comment, '') <> '{COMMENT}'", creatures)}
    fallback = {x.id: x.get("FallbackDifficultyID") for x in open_table("Difficulty").records}

    def resolve(creature, d):
        """Our creature_template_difficulty row CreatureTemplate::GetDifficulty picks for difficulty d."""
        seen = set()
        while d not in our_diff[creature]:
            if d in seen or d not in fallback:
                return None
            seen.add(d)
            d = fallback[d]
        return d

    # (target loot id, item) -> row; (creature, difficulty) rows whose LootID is set to the entry
    plan, set_loot, report, clones, item_clones = {}, set(), [], {}, set()
    for item in cand:
        e, quests = obj[item]
        exp = EXPANSIONS.get(e, str(e))
        tag = (item, ",".join(sorted(set(quests), key=int)[:5]), exp)
        if not lw_loot.get(item):
            go = lw_go.get(item)
            report.append(("skip", "no_lorewalker_creature_loot", *tag,
                           "LoreWalker gameobject_loot_template " + ",".join(sorted(go, key=int)) if go else ""))
            continue
        details, added = [], False
        for r in lw_loot[item]:
            users = lw_users.get(r["Entry"])
            if not users:
                details.append(f"loot {r['Entry']}: no LoreWalker creature uses it")
                continue
            for c in sorted(users, key=int):
                if c not in our_tpl:
                    details.append(f"creature {c}: not in our creature_template")
                    continue
                diffs = spawn_diff[c] or set(our_diff[c]) or {0}
                for d in sorted(diffs):
                    rd = resolve(c, d)
                    if rd is None:
                        details.append(f"creature {c} difficulty {d}: no creature_template_difficulty row")
                        continue
                    loot = our_diff[c][rd]
                    note = ""
                    if loot == "0" or loot == c:
                        # The update is guarded on LootID = 0: a no-op where the entry is already the loot id,
                        # so the generated file is the same before and after the migration is applied.
                        set_loot.add((c, rd))
                        if loot == "0" or c not in has_rows:
                            note = " LootID 0->entry" + (" (activates our existing rows of loot id %s)" % c
                                                         if c in has_rows else "")
                        loot = c
                    key = (loot, item)
                    if key not in plan or float(r["Chance"]) > float(plan[key]["Chance"]):
                        plan[key] = dict(r, Entry=loot)
                    added = True
                    details.append(f"creature {c} '{our_tpl[c]}' diff {rd} loot {loot}{note} "
                                   f"(LoreWalker loot {r['Entry']}, {spawns[c]} spawns, chance {r['Chance']})")
        if added:
            if item not in known:
                clones[item] = e
                details.append(f"item_sparse clone '{names.get(item, 'Item ' + item)}'")
            if item not in item_rows:
                item_clones.add(item)
                details.append("item clone (no Item.db2 row)")
            report.append(("add", "lorewalker_creature_loot", *tag, "; ".join(dict.fromkeys(details))))
        else:
            report.append(("skip", details[0].split(": ", 1)[-1].replace(" ", "_") if details else "no_target", *tag,
                           "; ".join(dict.fromkeys(details))))
    for item in sorted(sources, key=int):
        e, quests = obj[item]
        report.append(("skip", "item_has_source", item, ",".join(sorted(set(quests), key=int)[:5]),
                       EXPANSIONS.get(e, str(e)), sources[item]))

    # GroupId: keep LoreWalker's unless one of our rows of the target loot id uses it.
    groups = defaultdict(set)
    for r in ours(a.stack, "SELECT DISTINCT Entry, GroupId FROM creature_loot_template WHERE GroupId <> 0 AND Entry IN ({ids})"
                           f" AND IFNULL(Comment, '') <> '{COMMENT}'", {k[0] for k in plan}):
        groups[r["Entry"]].add(r["GroupId"])
    regroup = 0
    out_rows = []
    for (loot, item) in sorted(plan, key=lambda k: (int(k[0]), int(k[1]))):
        r = plan[(loot, item)]
        g = r["GroupId"]
        if g != "0" and g in groups[loot]:
            g = "0"
            regroup += 1
        out_rows.append(f"({loot}, 0, {item}, {r['Chance']}, {r['QuestRequired']}, 1, {g}, {r['MinCount']}, "
                        f"{r['MaxCount']}, {lit(COMMENT)})")

    out = ["-- Creature drops of ITEM quest-objective items nothing in our DB supplies, ported from LoreWalker's",
           "-- creature_loot_template onto our creatures' loot ids. Generated by",
           "-- contrib/bots/gen_lw_quest_item_creature_loot.py.", ""]
    by_c = defaultdict(set)
    for c, d in set_loot:
        by_c[c].add(d)
    for c in sorted(by_c, key=int):
        ds = ", ".join(map(str, sorted(by_c[c])))
        out.append(f"UPDATE `creature_template_difficulty` SET `LootID` = {c} WHERE `Entry` = {c} "
                   f"AND `DifficultyID` IN ({ds}) AND `LootID` = 0;")
    pairs = [f"({l}, {i})" for (l, i) in sorted(plan, key=lambda k: (int(k[0]), int(k[1])))]
    for i in range(0, len(pairs), 500):
        out.append("DELETE FROM `creature_loot_template` WHERE `ItemType` = 0 AND (`Entry`, `Item`) IN ("
                   + ", ".join(pairs[i:i + 500]) + ");")
    cols = "`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`"
    for i in range(0, len(out_rows), 500):
        out.append(f"INSERT INTO `creature_loot_template` ({cols}) VALUES\n" + ",\n".join(out_rows[i:i + 500]) + ";")
    Path(a.out).write_text("\n".join(out) + "\n")

    hf = ["-- item_sparse (and, for an item with no Item.db2 row, item) clones for the ITEM quest-objective items",
          "-- gen_lw_quest_item_creature_loot.py ports a creature drop for that have no ItemSparse row (the core skips",
          "-- a loot row of an item with no ItemTemplate). Generated by contrib/bots/gen_lw_quest_item_creature_loot.py.", "",
          f"DELETE FROM `item_sparse` WHERE `ID` IN (SELECT `RecordId` FROM `hotfix_data` WHERE `Id` BETWEEN {HOTFIX_BASE}"
          f" AND {HOTFIX_LAST});",
          f"DELETE FROM `item` WHERE `ID` IN (SELECT `RecordId` FROM `hotfix_data` WHERE `Id` BETWEEN {HOTFIX_BASE}"
          f" AND {HOTFIX_LAST});",
          f"DELETE FROM `hotfix_data` WHERE `Id` BETWEEN {HOTFIX_BASE} AND {HOTFIX_LAST};"]
    order = sorted(clones, key=int)
    if len(order) > HOTFIX_LAST - HOTFIX_BASE + 1:
        sys.exit("hotfix id range overflow")
    if order:
        hf.append(f"DELETE FROM `item_sparse` WHERE `ID` IN ({', '.join(order)});")
        hf.append("DROP TEMPORARY TABLE IF EXISTS `tmp_item_sparse_proto`;")
        hf.append(f"CREATE TEMPORARY TABLE `tmp_item_sparse_proto` AS SELECT * FROM `item_sparse` WHERE `ID` = {PROTO_ITEM};")
        for i in order:
            ex = clones[i] if 0 <= clones[i] <= 11 else 9
            hf.append(f"UPDATE `tmp_item_sparse_proto` SET `ID` = {i}, `Display` = {lit(names.get(i, 'Item ' + i))}, "
                      f"`Description` = '', `Stackable` = 20, `MaxCount` = 20, `Flags1` = 67648, `Flags2` = 8192, "
                      f"`Bonding` = 4, `OverallQualityID` = 1, `ExpansionID` = {ex}, `VerifiedBuild` = {SPARSE_BUILD};")
            hf.append("INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;")
        hf.append("DROP TEMPORARY TABLE `tmp_item_sparse_proto`;")
        iorder = [i for i in order if i in item_clones]
        if iorder:
            hf.append(f"DELETE FROM `item` WHERE `ID` IN ({', '.join(iorder)});")
            hf.append(f"INSERT INTO `item` (`ID`, {', '.join(f'`{c}`' for c in ITEM_COLS)}, `VerifiedBuild`) VALUES")
            rows = []
            for i in iorder:
                v = {c: proto.get(c) for c in ITEM_COLS}
                # Item.db2 quest items before Midnight carry ItemSquishEraID 0, Midnight's carry 2 (the prototype's).
                v["ItemSquishEraID"] = proto.get("ItemSquishEraID") if clones[i] == 11 else 0
                rows.append(f"({i}, {', '.join(str(v[c]) for c in ITEM_COLS)}, {SPARSE_BUILD})")
            hf.append(",\n".join(rows) + ";")
        hf.append("INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES")
        hrows = []
        for k, i in enumerate(order):
            hrows.append(f"({HOTFIX_BASE + k}, {HOTFIX_BASE + k}, {sparse_hash}, {i}, 1, {SPARSE_BUILD})")
            if i in item_clones:
                hrows.append(f"({HOTFIX_BASE + k}, {HOTFIX_BASE + k}, {item_hash}, {i}, 1, {SPARSE_BUILD})")
        hf.append(",\n".join(hrows) + ";")
    Path(a.hotfix_out).write_text("\n".join(hf) + "\n")

    with open(a.report, "w") as f:
        f.write("result\treason\titem\tquests\texpansion\tdetail\n")
        for t in sorted(report, key=lambda t: (t[0], t[1], int(t[2]))):
            f.write("\t".join(t) + "\n")
    counts = defaultdict(int)
    by_exp = defaultdict(lambda: defaultdict(int))
    for t in report:
        counts[(t[0], t[1])] += 1
        by_exp[t[4]][t[0] if t[1] != "item_has_source" else "has_source"] += 1
    print(f"objective items {len(obj)}; with a source {len(sources)}; without {len(cand)}; "
          f"loot rows {len(out_rows)} on {len({k[0] for k in plan})} loot ids; guarded LootID = entry update on {len(by_c)} creatures "
          f"({len(set_loot)} difficulty rows); GroupId to 0 on {regroup} rows; item_sparse clones {len(clones)}, item clones {len(item_clones)}")
    for k, v in sorted(counts.items()):
        print(f"  {v}\t{k[0]}\t{k[1]}")
    print("by expansion (lowest quest Expansion of the item): add / skip / has_source")
    for e in sorted(by_exp):
        print(f"  {e}\t{by_exp[e]['add']}\t{by_exp[e]['skip']}\t{by_exp[e]['has_source']}")


if __name__ == "__main__":
    main()
