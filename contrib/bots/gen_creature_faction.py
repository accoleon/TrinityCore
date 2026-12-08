#!/usr/bin/env python3
"""Generate the world migration that replaces the placeholder faction 35 on every spawned creature template.

TDB ships creature_template.faction = 0 for many templates, and 2026_10_02_01_world_creature_faction_zero.sql
turns that into 35 (friendly to both teams). A template that is spawned (creature.id) and still at 35 takes the
first answer of:
  1. the client's CreatureDifficulty.db2 FactionID (parent lookup = CreatureID); a row that says 35 keeps 35;
  2. stefalwow's sniffed `UPDATE creature_template SET faction = N ... WHERE entry = M` rows (the last row in
     file order wins; a 35 is no answer);
  3. LoreWalker's creature_template.faction where it is neither 0 nor 35 (a TSV: entry faction npcflag
     unit_flags AIName ScriptName).
A value with no FactionTemplate.db2 row is dropped. With --exclude-lw-npc, a LoreWalker value that
would make a template with npcflag gossip/questgiver/vendor hostile to both teams is not applied.

Usage:
  gen_creature_faction.py --stack i1606 --lw-ct build/i1606/lw_ct.tsv --out WORLD.sql [--report FILE.tsv]
        [--stefalwow third-party-cores/stefalwow] [--dbc data/dbc/enUS] [--exclude-lw-npc]
"""
import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
for cand in (REPO, REPO.parents[2] if len(REPO.parents) > 2 else REPO, Path("/home/accoleon/wowmidnight")):
    if (cand / "dev-tools/wowdb2").is_dir():
        sys.path.insert(0, str(cand / "dev-tools/wowdb2"))
        ROOT = cand
        break
from wowdb2.db2 import DB2            # noqa: E402
from wowdb2.tables import Field, Table, TABLES  # noqa: E402

CD_TABLE = Table(
    name="CreatureDifficulty", file_data_id=879282, index_field=-1, index_name="ID", parent_index_field=5,
    parent_name="CreatureID", field_count=6, file_field_count=5, layout_hash=0x29113DAF,
    names_from="DB2Metadata.h", loadinfo="CreatureDifficultyLoadInfo",
    fields=(
        Field(0, "LevelDeltaMin", "INT", 1, True, True, ("LevelDeltaMin",)),
        Field(1, "LevelDeltaMax", "INT", 1, True, True, ("LevelDeltaMax",)),
        Field(2, "FactionID", "SHORT", 1, False, True, ("FactionID",)),
        Field(3, "ContentTuningID", "INT", 1, True, True, ("ContentTuningID",)),
        Field(4, "Flags1", "INT", 9, True, True, tuple("Flags%d" % i for i in range(1, 10))),
        Field(5, "CreatureID", "INT", 1, True, False, ("CreatureID",)),
    ))

NPC_MASK = 0x1 | 0x2 | 0x80 | 0x4000 | 0x10000  # gossip, questgiver, vendor, trainer-ish bits
UPD = re.compile(r"UPDATE\s+`?creature_template`?\s+SET\s+(.*?)\s+WHERE\s+(.*?);", re.I)
SETF = re.compile(r"`?faction`?\s*=\s*(\d+)", re.I)
WHE = re.compile(r"^`?(?:entry|id)`?\s*=\s*(\d+)$", re.I)


def ours(stack):
    out = subprocess.run([str(ROOT / "tools/observe/observe"), stack, "db", "--database", "world",
                          "SELECT ct.entry, ct.name, ct.npcflag FROM creature_template ct WHERE ct.faction = 35 "
                          "AND ct.entry IN (SELECT id FROM creature) ORDER BY ct.entry"],
                         check=True, capture_output=True, text=True).stdout.splitlines()[1:]
    rows = {}
    for ln in out:
        e, name, flag = ln.split("\t")[:3]
        rows[int(e)] = (name, int(flag))
    return rows


def factiontemplates(dbc):
    ft = DB2.open("FactionTemplate", dbc)
    return {r.id: r for r in ft.records}


def reaction(fts, fid, player):
    f, p = fts[fid], fts[player]
    pf = p["Faction"]
    if pf in [f["Enemies%d" % i] for i in range(1, 9)]:
        return "hostile"
    if pf in [f["Friend%d" % i] for i in range(1, 9)]:
        return "friendly"
    if f["EnemyGroup"] & p["FactionGroup"]:
        return "hostile"
    if f["FriendGroup"] & p["FactionGroup"]:
        return "friendly"
    return "neutral"


def reaction_class(fts, fid):
    a, h = reaction(fts, fid, 1), reaction(fts, fid, 2)   # FactionTemplate 1 Human, 2 Orc
    return a if a == h else "mixed"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--lw-ct", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report")
    ap.add_argument("--stefalwow", default=str(ROOT / "third-party-cores/stefalwow"))
    ap.add_argument("--dbc", default=str(ROOT / "data/dbc/enUS"))
    ap.add_argument("--exclude-lw-npc", action="store_true")
    a = ap.parse_args()

    rows = ours(a.stack)
    fts = factiontemplates(a.dbc)

    cd = DB2(os.path.join(a.dbc, "CreatureDifficulty.db2"), layout=CD_TABLE)
    db2 = {}
    for r in cd.records:
        db2.setdefault(r.parent_id, r["FactionID"])   # first row of the creature

    sniff = {}
    base = Path(a.stefalwow) / "sql"
    for p in sorted(base.rglob("*.sql")):
        try:
            text = p.read_text(errors="replace")
        except OSError:
            continue
        for m in UPD.finditer(text):
            fm = SETF.search(m.group(1))
            wm = WHE.match(m.group(2).strip())
            if fm and wm and int(fm.group(1)) != 35:
                sniff[int(wm.group(1))] = int(fm.group(1))

    lw = {}
    with open(a.lw_ct) as fh:
        for ln in fh:
            f = ln.rstrip("\n").split("\t")
            if len(f) >= 3 and f[0].isdigit():
                lw[int(f[0])] = (int(f[1]), int(f[2]))

    decided = {"CreatureDifficulty.db2": 0, "stefalwow sniff": 0, "LoreWalker": 0}
    keep, dropped_ft, lw_npc_hostile, lw_npc_excluded = 0, 0, [], 0
    result = []
    for entry, (name, npc) in sorted(rows.items()):
        val = src = None
        if entry in db2:
            if db2[entry] in fts and db2[entry] != 35:
                val, src = db2[entry], "CreatureDifficulty.db2"
            elif db2[entry] == 35:
                keep += 1
                continue
            else:
                dropped_ft += 1
        if val is None and entry in sniff:
            if sniff[entry] in fts:
                val, src = sniff[entry], "stefalwow sniff"
            else:
                dropped_ft += 1
        if val is None and entry in lw:
            v = lw[entry][0]
            if v not in (0, 35):
                if v in fts:
                    val, src = v, "LoreWalker"
                else:
                    dropped_ft += 1
        if val is None:
            keep += 1
            continue
        cls = reaction_class(fts, val)
        if src == "LoreWalker" and npc & NPC_MASK and cls == "hostile":
            lw_npc_hostile.append((entry, name, npc, val))
            if a.exclude_lw_npc:
                lw_npc_excluded += 1
                keep += 1
                continue
        decided[src] += 1
        result.append((entry, name, npc, val, src, cls))

    classes = {}
    for r in result:
        classes[r[5]] = classes.get(r[5], 0) + 1
    L = ["-- Generated by contrib/bots/gen_creature_faction.py. Every statement is guarded by faction = 35.",
         "-- %d spawned templates at 35: %d change (%s), %d keep 35 (no source, or the DB2 says 35);"
         % (len(rows), len(result), ", ".join("%d %s" % (v, k) for k, v in decided.items()), keep),
         "-- reaction of the new values (Alliance/Horde): %s." % ", ".join("%s %d" % kv for kv in sorted(classes.items())),
         ""]
    for entry, name, npc, val, src, cls in result:
        L.append("UPDATE `creature_template` SET `faction` = %d WHERE `entry` = %d AND `faction` = 35; -- %s [%s]"
                 % (val, entry, name.replace("\n", " "), src))
    Path(a.out).write_text("\n".join(L) + "\n")
    if a.report:
        Path(a.report).write_text("entry\tname\tnpcflag\tfaction\tsource\treaction\n" + "".join(
            "%d\t%s\t%d\t%d\t%s\t%s\n" % r for r in result))
    print("spawned at 35: %d; change %d; by source %s; keep %d; dropped (no FactionTemplate) %d"
          % (len(rows), len(result), decided, keep, dropped_ft))
    print("reaction classes:", classes)
    print("LoreWalker hostile with npcflag (gossip/questgiver/vendor/trainer): %d, excluded %d"
          % (len(lw_npc_hostile), lw_npc_excluded))
    for r in lw_npc_hostile[:15]:
        print("  ", r)


main()
