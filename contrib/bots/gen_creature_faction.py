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
A value with no FactionTemplate.db2 row is dropped. With --exclude-lw-npc, a value from any source that
would make a template with npcflag gossip/questgiver/vendor/trainer hostile to both teams is not applied
(the template keeps 35). A value hostile to one team only (a faction-aligned giver) is applied.
A template whose value (not from LoreWalker, with no LoreWalker value besides 0/35) carries a reputation that a new
player has not raised to Friendly keeps 35 as well. A faction with a reputation is
judged by the rank a new player holds with it (a friendship faction starts at its lowest rank: hostile).
With --assume-applied FILE, the templates a previous run of this generator updated (the UPDATE lines of FILE)
count as still at 35, so the result can be recomputed on a world where that file is already applied.

Usage:
  gen_creature_faction.py --stack i1606 --lw-ct build/i1606/lw_ct.tsv --out WORLD.sql [--report FILE.tsv]
        [--stefalwow third-party-cores/stefalwow] [--dbc data/dbc/enUS] [--exclude-lw-npc]
        [--assume-applied PREVIOUS.sql]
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


def ours(stack, applied=None):
    extra = ""
    if applied:
        ids = sorted(set(re.findall(r"`entry`\s*=\s*(\d+)\s+AND\s+`faction`\s*=\s*35", Path(applied).read_text())))
        extra = " OR ct.entry IN (%s)" % ",".join(ids)
    out = subprocess.run([str(ROOT / "tools/observe/observe"), stack, "db", "--database", "world",
                          "SELECT ct.entry, ct.name, ct.npcflag FROM creature_template ct WHERE (ct.faction = 35" + extra + ") "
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


REP_NEUTRAL_RANK = 3
REP_THRESHOLDS = (-42000, -6000, -3000, 0, 3000, 9000, 21000, 42000)   # Hated .. Exalted
REP = {}


def load_reputation(dbc):
    REP["faction"] = {r.id: r for r in DB2.open("Faction", dbc).records}
    fr = {}
    for r in DB2.open("FriendshipRepReaction", dbc).records:
        fr.setdefault(r["FriendshipRepID"], []).append(r["ReactionThreshold"])
    REP["friendship"] = {k: sorted(v) for k, v in fr.items()}


def reputation_rank(fid_faction, race):
    """Rank (0 Hated .. 7 Exalted) a fresh player of the race holds with a reputation faction, as the core's
    ReputationMgr computes it; None when the faction has no reputation."""
    fac = REP["faction"].get(fid_faction)
    if fac is None or fac["ReputationIndex"] < 0:
        return None
    base = 0
    for i in range(1, 5):
        mask = (fac["ReputationRaceMask%d1" % i] & 0xFFFFFFFF) | ((fac["ReputationRaceMask%d2" % i] & 0xFFFFFFFF) << 32)
        cmask = fac["ReputationClassMask%d" % i]
        if (mask == 0 or mask >> (race - 1) & 1) and (cmask == 0 or cmask & 1):    # warrior
            base = fac["ReputationBase%d" % i]
            break
    th = REP["friendship"].get(fac["FriendshipRepID"]) if fac["FriendshipRepID"] else None
    th = th or REP_THRESHOLDS
    return max(sum(1 for t in th if base >= t) - 1, 0)


def reaction_class(fts, fid):
    """hostile / friendly / neutral when both teams get that reaction, else mixed. A template whose faction
    carries a reputation is judged by the player's reputation rank (hostile at Unfriendly or below, the ranks at which the core refuses an interaction)."""
    out = []
    for race in (1, 2):    # Human, Orc
        rank = reputation_rank(fts[fid]["Faction"], race) if "faction" in REP else None
        if rank is None:
            out.append(reaction(fts, fid, race))
        else:
            out.append("hostile" if rank <= 2 else "friendly" if rank >= 4 else "neutral")
    return out[0] if out[0] == out[1] else "mixed"


def reputation_gated(fts, fid):
    """True when the template's faction carries a reputation a new player has not raised to Friendly."""
    return any((reputation_rank(fts[fid]["Faction"], race) or 9) < 4 for race in (1, 2))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--lw-ct", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report")
    ap.add_argument("--stefalwow", default=str(ROOT / "third-party-cores/stefalwow"))
    ap.add_argument("--dbc", default=str(ROOT / "data/dbc/enUS"))
    ap.add_argument("--exclude-lw-npc", action="store_true")
    ap.add_argument("--assume-applied")
    a = ap.parse_args()

    rows = ours(a.stack, a.assume_applied)
    fts = factiontemplates(a.dbc)
    load_reputation(a.dbc)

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

    lw_set = {e for e, (v, _) in lw.items() if v not in (0, 35)}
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
        gated = (src != "LoreWalker" and entry not in lw_set and reputation_gated(fts, val)) \
            if npc & NPC_MASK and cls != "hostile" else False
        if npc & NPC_MASK and (cls == "hostile" or gated):
            lw_npc_hostile.append((entry, name, npc, val, src))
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
    print("hostile with npcflag (gossip/questgiver/vendor/trainer): %d, excluded %d"
          % (len(lw_npc_hostile), lw_npc_excluded))
    for r in lw_npc_hostile:
        print("  ", r)


main()
