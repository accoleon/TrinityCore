#!/usr/bin/env python3
"""Generate the world migrations that port LoreWalker's quest relations and the spawns of their givers.

Relations (`--out-relations`): every LoreWalker creature_queststarter, creature_questender,
gameobject_queststarter and gameobject_questender row whose quest and creature/gameobject template exist in our
world DB and that our DB lacks. Skipped, with the reason in the report:
  - the quest is disabled (a `disables` row of sourceType 1, the core's DISABLE_TYPE_QUEST) or carries
    QUEST_FLAGS_DEPRECATED (0x4000, "not generally available"): our DB keeps it unstartable on purpose;
  - a creature relation whose template lacks UNIT_NPC_FLAG_QUESTGIVER in our DB and in LoreWalker's (the core logs
    the row); when LoreWalker's template has the flag, our template gets `npcflag | 2`;
  - a gameobject relation whose template is neither GAMEOBJECT_TYPE_QUESTGIVER nor a goober without page or gossip.

Spawns (`--out-spawns`): the LoreWalker creature and gameobject spawns of every relation entry (the ported ones and
our own on a quest that is not skipped) that our DB spawns nowhere. Skipped entries: our SmartAI summons it
(action 12), creature_summon_groups or vehicle_template_accessory places it, a C++ script names the entry.
A spawn row is copied with its creature_addon (PathId 0, auras the core accepts), game_event_creature /
game_event_gameobject rows and its (PhaseId, PhaseGroup) and terrainSwapMap when our own spawns on that map use
the same values (else phase 0 / -1); a spawn that would move to phase 0 is ported only when every spawn of
the entry would. Normalised as ObjectMgr::LoadCreatures repairs it: spawnDifficulties reduced
to the map's MapDifficulty ids, modelid 0, equipment_id 0 without a creature_equip_template row, npcflag and
unit_flags* overrides NULL, curHealthPct NULL, MovementType 2 -> 0, wander_distance/MovementType 1 consistent.
A spawn row is garbage, and skipped, when:
  - its position is at the map origin (|x| < 2 and |y| < 2) or not finite;
  - terrainSwapMap is neither -1, 0 (an unset default, written -1) nor a Map.db2 child of the spawn map;
  - (gameobject) its rotation is not a unit quaternion (|q| off 1 by more than 0.01), state is not 0/1/2 or
    animprogress is above 255: the columns are shifted; a numeric ScriptName alone is kept (ScriptName is written
    empty) when the orientation equals the rotation quaternion's yaw (2 * atan2(z, w)) within 0.01 rad, which shows
    the position and rotation columns are aligned, and is garbage otherwise;
  - (creature) MovementType above 2, a negative spawntimesecs or wander_distance, or a numeric ScriptName;
  - the map has no Map.db2 row or no spawn difficulty of the row survives.
A gameobject spawn within SAME_OBJECT_YD of one of our spawns of a gameobject template with the same name and type
is the same object under another entry and is not ported (reason in the report).
Spawns of one entry within DUP_YD of each other are one spawn (the lowest LoreWalker guid wins).

The generator's own output is not counted as ours: the guid ranges below, and the relation pairs found in the
existing --out-relations file, so a rerun on a database that applied the migrations writes the same files.

Usage:
  gen_lw_quest_relations.py --stack i1532 --out-relations REL.sql --out-spawns SPAWNS.sql --report FILE.tsv
"""
import argparse
import math
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

REPO = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(REPO / "dev-tools/wowdb2"))
from wowdb2.db2 import open_table  # noqa: E402

C_BASE, C_LAST = 99480000, 99499999
G_BASE, G_LAST = 99500000, 99504999
DUP_YD = 3.0
SAME_OBJECT_YD = 10.0
YAW_TOL = 0.01
QUEST_FLAGS_DEPRECATED = 0x4000
NPC_QUESTGIVER = 2
GO_QUESTGIVER, GO_GOOBER = 2, 10
REL_TABLES = (("creature_queststarter", "c", "starter"), ("creature_questender", "c", "ender"),
              ("gameobject_queststarter", "g", "starter"), ("gameobject_questender", "g", "ender"))
EXPANSIONS = {0: "Classic", 1: "TBC", 2: "WotLK", 3: "Cataclysm", 4: "MoP", 5: "WoD", 6: "Legion", 7: "BfA",
              8: "Shadowlands", 9: "Dragonflight", 10: "The War Within", 11: "Midnight"}
C_COLS = ("guid", "id", "map", "zoneId", "areaId", "spawnDifficulties", "phaseUseFlags", "PhaseId", "PhaseGroup",
          "terrainSwapMap", "modelid", "equipment_id", "position_x", "position_y", "position_z", "orientation",
          "spawntimesecs", "wander_distance", "currentwaypoint", "curHealthPct", "MovementType", "npcflag",
          "unit_flags", "unit_flags2", "unit_flags3", "ScriptName", "StringId", "VerifiedBuild")
G_COLS = ("guid", "id", "map", "zoneId", "areaId", "spawnDifficulties", "phaseUseFlags", "PhaseId", "PhaseGroup",
          "terrainSwapMap", "position_x", "position_y", "position_z", "orientation", "rotation0", "rotation1",
          "rotation2", "rotation3", "spawntimesecs", "animprogress", "state", "ScriptName", "StringId", "VerifiedBuild")
A_COLS = ("guid", "PathId", "mount", "MountCreatureID", "StandState", "AnimTier", "VisFlags", "SheathState",
          "PvPFlags", "emote", "aiAnimKit", "movementAnimKit", "meleeAnimKit", "visibilityDistanceType", "auras")
CHUNK = 1000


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


def chunks(ids):
    ids = sorted(ids, key=int)
    for i in range(0, len(ids), CHUNK):
        yield ",".join(ids[i:i + CHUNK])


def lit(v):
    if v is None:
        return "NULL"
    try:
        float(v)
        return v
    except ValueError:
        return "'" + v.replace("\\", "\\\\").replace("'", "''") + "'"


def insert(table, rows, cols):
    out = []
    for i in range(0, len(rows), CHUNK):
        part = rows[i:i + CHUNK]
        out.append("INSERT INTO `%s` (%s) VALUES\n" % (table, ", ".join("`%s`" % c for c in cols))
                   + ",\n".join("(" + ", ".join(lit(r[c]) for c in cols) + ")" for r in part) + ";")
    return out


def own_pairs(path):
    """The (table, id, quest) triples an earlier run of this generator wrote to PATH, and ("npcflag", entry, "")
    for each creature_template it gave the QUESTGIVER flag."""
    found = set()
    p = Path(path)
    if not p.exists():
        return found
    table = None
    for line in p.read_text().splitlines():
        if line.startswith("UPDATE `creature_template` SET `npcflag`"):
            for e in re.search(r"IN \(([\d,]+)\)", line).group(1).split(","):
                found.add(("npcflag", e, ""))
            continue
        m = re.match(r"(?:INSERT INTO|DELETE FROM|UPDATE) `(\w+)`", line)
        if m:
            table = m.group(1)
            if not line.startswith("INSERT"):
                continue
        for a, b in re.findall(r"\((\d+), (\d+)\)", line):
            if table and table.endswith(("_queststarter", "_questender")):
                found.add((table, a, b))
    return found


def script_numbers():
    """Every integer literal of five or more digits in the C++ scripts."""
    scripts = Path(__file__).resolve().parents[2] / "src/server/scripts"
    out = subprocess.run(["rg", "-o", "-N", "--no-filename", r"\b[0-9]{5,7}\b", str(scripts)],
                         capture_output=True, text=True).stdout
    return set(out.split())


def finite(*vs):
    try:
        return all(math.isfinite(float(v)) for v in vs)
    except (TypeError, ValueError):
        return False


def is_num(s):
    return bool(s) and s.strip().lstrip("-").isdigit()


class Db2:
    def __init__(self):
        self.parent = {}
        for r in open_table("Map").records:
            self.parent[str(r.id)] = str(r.get("ParentMapID"))
        self.map_diff = defaultdict(set)
        for r in open_table("MapDifficulty").records:
            self.map_diff[str(r.parent_id)].add(str(r.get("DifficultyID")))
        self.spells = {r.id for r in open_table("SpellName").records}
        durations = {r.id: r.get("Duration") for r in open_table("SpellDuration").records}
        self.temporary = set()
        for r in open_table("SpellMisc").records:
            if r.get("DifficultyID") == 0 and durations.get(r.get("DurationIndex"), 0) > 0:
                self.temporary.add(r.parent_id)
        self.vehicle = {r.parent_id for r in open_table("SpellEffect").records if r.get("EffectAura") == 236}
        self.displays = {r.id for r in open_table("CreatureDisplayInfo").records}
        self.emotes = {r.id for r in open_table("Emotes").records}
        self.animkits = {r.id for r in open_table("AnimKit").records}


def difficulties(spawn, db2):
    m = spawn["map"]
    toks = [t.strip() for t in (spawn["spawnDifficulties"] or "").split(",") if t.strip()]
    if db2.parent.get(m) is None:
        return None
    keep = [t for t in toks if t in db2.map_diff.get(m, set())]
    if not keep and "0" in db2.map_diff.get(m, set()):
        keep = ["0"] if not toks or toks == ["0"] else []
    return ",".join(keep) or None


def yaw_matches(s):
    """True when the orientation equals the yaw of the rotation quaternion (x, y, z, w) modulo 2 pi."""
    if not finite(s["rotation0"], s["rotation1"], s["rotation2"], s["rotation3"], s["orientation"]):
        return False
    yaw = 2 * math.atan2(float(s["rotation2"]), float(s["rotation3"]))
    d = (yaw - float(s["orientation"])) % (2 * math.pi)
    return min(d, 2 * math.pi - d) <= YAW_TOL


def garbage(kind, s, db2):
    if not finite(s["position_x"], s["position_y"], s["position_z"], s["orientation"]):
        return "position not finite"
    if abs(float(s["position_x"])) < 2 and abs(float(s["position_y"])) < 2:
        return "position at the map origin"
    ts = s["terrainSwapMap"]
    if ts not in ("-1", "0") and db2.parent.get(ts) != s["map"]:
        return f"terrainSwapMap {ts} is not a terrain swap of map {s['map']} (column-shifted)"
    if is_num(s["ScriptName"]) and (kind != "g" or not yaw_matches(s)):
        return f"numeric ScriptName {s['ScriptName']} (column-shifted)"
    if kind == "g":
        if not finite(s["rotation0"], s["rotation1"], s["rotation2"], s["rotation3"]):
            return "rotation not finite (column-shifted)"
        n = math.sqrt(sum(float(s[f"rotation{i}"]) ** 2 for i in range(4)))
        if abs(n - 1) > 0.01:
            return f"rotation |q| = {n:.3f} (column-shifted)"
        if s["state"] not in ("0", "1", "2") or int(s["animprogress"]) > 255:
            return f"state {s['state']} animprogress {s['animprogress']} (column-shifted)"
    else:
        if int(s["MovementType"]) > 2 or int(s["spawntimesecs"]) < 0 or float(s["wander_distance"]) < 0:
            return "MovementType/spawntimesecs/wander_distance out of range (column-shifted)"
    if difficulties(s, db2) is None:
        return f"no spawn difficulty of '{s['spawnDifficulties'].strip()}' on map {s['map']}"
    return None


def dedup(spawns):
    kept = []
    for s in sorted(spawns, key=lambda r: int(r["guid"])):
        p = (s["map"], float(s["position_x"]), float(s["position_y"]), float(s["position_z"]))
        if any(q[0] == p[0] and sum((p[i] - q[i]) ** 2 for i in (1, 2, 3)) <= DUP_YD ** 2 for _, q in kept):
            continue
        kept.append((s, p))
    return [s for s, _ in kept]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stack", required=True)
    ap.add_argument("--out-relations", required=True)
    ap.add_argument("--out-spawns", required=True)
    ap.add_argument("--report", required=True)
    ap.add_argument("--risk", help="TSV of the guide accept rows whose quest gains its first starter")
    a = ap.parse_args()
    st = a.stack

    print("reading our world DB", file=sys.stderr)
    quests = {r["ID"]: r for r in ours(st, "SELECT ID, Flags, IFNULL(Expansion, -1) Expansion FROM quest_template")}
    disabled = {r["entry"] for r in ours(st, "SELECT entry FROM disables WHERE sourceType = 1")}
    ctpl = {r["entry"]: int(r["npcflag"]) for r in ours(st, "SELECT entry, npcflag FROM creature_template")}
    gtpl = {r["entry"]: r for r in ours(st, "SELECT entry, name, type, Data7, Data19 FROM gameobject_template")}
    mine = own_pairs(a.out_relations)
    for (t, e, _) in mine:
        if t == "npcflag" and e in ctpl:
            ctpl[e] &= ~NPC_QUESTGIVER  # the flag is this generator's own
    our_rel = {}
    for t, _, _ in REL_TABLES:
        our_rel[t] = {(r["id"], r["quest"]) for r in ours(st, f"SELECT id, quest FROM {t}")} - \
            {(i, q) for (tt, i, q) in mine if tt == t}
    c_spawned = {r["id"] for r in ours(st, f"SELECT DISTINCT id FROM creature WHERE guid NOT BETWEEN {C_BASE} AND {C_LAST}")}
    g_spawned = {r["id"] for r in ours(st, f"SELECT DISTINCT id FROM gameobject WHERE guid NOT BETWEEN {G_BASE} AND {G_LAST}")}
    c_phase = {(r["map"], r["PhaseId"], r["PhaseGroup"]) for r in ours(st, f"SELECT DISTINCT map, PhaseId, PhaseGroup FROM creature WHERE guid NOT BETWEEN {C_BASE} AND {C_LAST} UNION "
                                                                f"SELECT DISTINCT map, PhaseId, PhaseGroup FROM gameobject WHERE guid NOT BETWEEN {G_BASE} AND {G_LAST}")}
    c_swap = {(r["map"], r["terrainSwapMap"]) for r in ours(st, f"SELECT DISTINCT map, terrainSwapMap FROM creature WHERE guid NOT BETWEEN {C_BASE} AND {C_LAST} UNION "
                                                           f"SELECT DISTINCT map, terrainSwapMap FROM gameobject WHERE guid NOT BETWEEN {G_BASE} AND {G_LAST}")}
    g_own = defaultdict(list)  # (map, name, type) -> our gameobject spawn positions
    for r in ours(st, f"SELECT g.map, g.position_x x, g.position_y y, g.position_z z, t.name, t.type FROM gameobject g "
                      f"JOIN gameobject_template t ON t.entry = g.id WHERE g.guid NOT BETWEEN {G_BASE} AND {G_LAST}"):
        g_own[(r["map"], r["name"], r["type"])].append((float(r["x"]), float(r["y"]), float(r["z"])))
    summoned = defaultdict(set)
    for r in ours(st, "SELECT DISTINCT action_param1 e FROM smart_scripts WHERE action_type = 12"):
        summoned[r["e"]].add("SmartAI summon")
    for r in ours(st, "SELECT DISTINCT entry e FROM creature_summon_groups"):
        summoned[r["e"]].add("creature_summon_groups")
    for r in ours(st, "SELECT DISTINCT accessory_entry e FROM vehicle_template_accessory"):
        summoned[r["e"]].add("vehicle_template_accessory")
    equip = {(r["CreatureID"], r["ID"]) for r in ours(st, "SELECT CreatureID, ID FROM creature_equip_template")}
    events = {r["eventEntry"] for r in ours(st, "SELECT eventEntry FROM game_event")}
    regen = {r["entry"]: r["RegenHealth"] for r in ours(st, "SELECT entry, RegenHealth FROM creature_template")}
    scripted = script_numbers()

    print("reading LoreWalker", file=sys.stderr)
    lw_ctpl = {r["entry"]: int(r["npcflag"]) for r in lw("SELECT entry, npcflag FROM creature_template")}
    lw_rel = {t: lw(f"SELECT id, quest FROM {t}") for t, _, _ in REL_TABLES}

    def quest_skip(q):
        if q in disabled:
            return "quest disabled (disables sourceType 1)"
        if int(quests[q]["Flags"]) & QUEST_FLAGS_DEPRECATED:
            return "quest QUEST_FLAGS_DEPRECATED (0x4000)"
        return None

    def exp_of(q):
        e = int(quests[q]["Expansion"]) if q in quests else -1
        return EXPANSIONS.get(e, "unknown")

    report = []
    counts = defaultdict(lambda: defaultdict(int))
    add_rel = defaultdict(list)
    npcflag_fix = set()
    seen = defaultdict(set)
    starter_quests_before = {q for t in ("creature_queststarter", "gameobject_queststarter") for (_, q) in our_rel[t]}
    for t, kind, role in REL_TABLES:
        for r in lw_rel[t]:
            i, q = r["id"], r["quest"]
            if q not in quests:
                continue  # a quest our DB does not have is out of scope
            tpl_ok = (i in ctpl) if kind == "c" else (i in gtpl)
            if not tpl_ok:
                continue  # a template our DB does not have is out of scope
            if (i, q) in our_rel[t] or (i, q) in seen[t]:
                continue  # ours already, or a LoreWalker duplicate row
            seen[t].add((i, q))
            reason = quest_skip(q)
            if reason is None and kind == "c" and not ctpl[i] & NPC_QUESTGIVER and not lw_ctpl.get(i, 0) & NPC_QUESTGIVER:
                reason = "creature is not UNIT_NPC_FLAG_QUESTGIVER in either DB"
            if reason is None and kind == "g":
                g = gtpl[i]
                if not (g["type"] == str(GO_QUESTGIVER) or (g["type"] == str(GO_GOOBER) and g["Data7"] == "0" and g["Data19"] == "0")):
                    reason = f"gameobject type {g['type']} is not a quest giver"
            ex = exp_of(q)
            if reason:
                report.append(("relation", "skip", t, i, q, ex, reason))
                counts[ex][f"{t} skip"] += 1
                continue
            note = ""
            if kind == "c" and not ctpl[i] & NPC_QUESTGIVER:
                npcflag_fix.add(i)
                note = "; creature_template npcflag |= 2"
            if role == "starter":
                note += "; quest had no starter" if q not in starter_quests_before else "; adds a giver"
            add_rel[t].append({"id": i, "quest": q})
            report.append(("relation", "add", t, i, q, ex, note.lstrip("; ")))
            counts[ex][f"{t} add"] += 1

    # spawn candidates: every relation entry on a quest that is not skipped
    want = {"c": defaultdict(set), "g": defaultdict(set)}
    for t, kind, _ in REL_TABLES:
        pairs = set(our_rel[t]) | {(r["id"], r["quest"]) for r in add_rel[t]}
        for i, q in pairs:
            if q in quests and quest_skip(q) is None:
                want[kind][i].add(q)
    c_need = {e: qs for e, qs in want["c"].items() if e not in c_spawned}
    g_need = {e: qs for e, qs in want["g"].items() if e not in g_spawned}

    print(f"reading LoreWalker spawns of {len(c_need)} creatures, {len(g_need)} gameobjects", file=sys.stderr)
    lw_c, lw_g = defaultdict(list), defaultdict(list)
    for ids in chunks(c_need):
        for r in lw(f"SELECT * FROM creature WHERE id IN ({ids})"):
            lw_c[r["id"]].append(r)
    for ids in chunks(g_need):
        for r in lw(f"SELECT * FROM gameobject WHERE id IN ({ids})"):
            lw_g[r["id"]].append(r)
    db2 = Db2()

    c_rows, a_rows, ce_rows, g_rows, ge_rows = [], [], [], [], []
    guid_map = {}
    cguid, gguid = C_BASE, G_BASE
    for kind, need, spawns in (("c", c_need, lw_c), ("g", g_need, lw_g)):
        table = "creature" if kind == "c" else "gameobject"
        for e in sorted(need, key=int):
            qs = sorted(need[e], key=int)
            ex = exp_of(qs[0])
            tag = ("spawn", None, table, e, ",".join(qs), ex)
            if not spawns.get(e):
                report.append(tag[:1] + ("skip",) + tag[2:] + ("LoreWalker has no spawn",))
                counts[ex][f"{table} entry no LoreWalker spawn"] += 1
                continue
            if kind == "c" and e in summoned:
                report.append(tag[:1] + ("skip",) + tag[2:] + ("our DB places it: " + ", ".join(sorted(summoned[e])),))
                counts[ex][f"{table} entry placed by our scripts"] += 1
                continue
            if e in scripted:
                report.append(tag[:1] + ("skip",) + tag[2:] + ("a C++ script names the entry",))
                counts[ex][f"{table} entry named in C++"] += 1
                continue
            good = []
            for s in spawns[e]:
                why = garbage(kind, s, db2)
                if why:
                    report.append(("spawn", "skip", table, e, ",".join(qs), ex, f"LoreWalker guid {s['guid']}: {why}"))
                    counts[ex][f"{table} spawn garbage"] += 1
                else:
                    good.append(s)
            if kind == "g":
                tpl = gtpl[e]
                rest = []
                for s in good:
                    p = (float(s["position_x"]), float(s["position_y"]), float(s["position_z"]))
                    near = [q for q in g_own.get((s["map"], tpl["name"], tpl["type"]), [])
                            if sum((p[i] - q[i]) ** 2 for i in range(3)) <= SAME_OBJECT_YD ** 2]
                    if near:
                        report.append(("spawn", "skip", table, e, ",".join(qs), ex,
                                       f"LoreWalker guid {s['guid']}: within {SAME_OBJECT_YD:g} yd of our spawn of "
                                       f"another '{tpl['name']}' entry (the same object under another entry)"))
                        counts[ex][f"{table} spawn same object"] += 1
                    else:
                        rest.append(s)
                good = rest
            kept = dedup(good)
            if len(good) - len(kept):
                counts[ex][f"{table} spawn duplicate"] += len(good) - len(kept)
            # A spawn in a LoreWalker phase our DB does not use would be moved to phase 0 and seen by everyone:
            # when the entry has a spawn that keeps its phase (phase 0 or one ours uses on that map), only those
            # are ported; the moved ones are ported only when the entry has nothing else.
            stays = [s for s in kept if (s["map"], s["PhaseId"], s["PhaseGroup"]) in c_phase]
            if stays and len(stays) < len(kept):
                for s in kept:
                    if s not in stays:
                        report.append(("spawn", "skip", table, e, ",".join(qs), ex,
                                       f"LoreWalker guid {s['guid']}: phase {s['PhaseId']}/{s['PhaseGroup']} on map "
                                       f"{s['map']} is not ours and the entry has a spawn that keeps its phase"))
                        counts[ex][f"{table} spawn phase-moved skip"] += 1
                kept = stays
            for s in kept:
                n = dict(s)
                n["spawnDifficulties"] = difficulties(s, db2)
                n["zoneId"] = n["areaId"] = "0"
                n["VerifiedBuild"] = "0"
                n["StringId"] = None
                n["ScriptName"] = ""
                notes = []
                if (s["map"], s["PhaseId"], s["PhaseGroup"]) not in c_phase:
                    if s["PhaseId"] != "0" or s["PhaseGroup"] != "0":
                        notes.append(f"phase {s['PhaseId']}/{s['PhaseGroup']} -> 0")
                    n["PhaseId"] = n["PhaseGroup"] = "0"
                    n["phaseUseFlags"] = "0"
                if n["PhaseId"] != "0" and n["PhaseGroup"] != "0":
                    n["PhaseGroup"] = "0"
                if s["terrainSwapMap"] != "-1" and (s["map"], s["terrainSwapMap"]) not in c_swap:
                    n["terrainSwapMap"] = "-1"
                if kind == "c":
                    if cguid > C_LAST:
                        sys.exit("creature guid range overflow")
                    n["guid"] = str(cguid)
                    cguid += 1
                    n["modelid"] = "0"
                    if (e, s["equipment_id"]) not in equip:
                        n["equipment_id"] = "0"
                    n["npcflag"] = n["unit_flags"] = n["unit_flags2"] = n["unit_flags3"] = None
                    n["curHealthPct"] = None
                    n["currentwaypoint"] = "0"
                    mt, wd = int(s["MovementType"]), float(s["wander_distance"])
                    if mt == 2:
                        mt = 0
                    if mt == 1 and wd < 0.1:
                        mt = 0
                    if mt == 0:
                        wd = 0
                    n["MovementType"], n["wander_distance"] = str(mt), (s["wander_distance"] if wd else "0")
                    c_rows.append(n)
                else:
                    if gguid > G_LAST:
                        sys.exit("gameobject guid range overflow")
                    n["guid"] = str(gguid)
                    gguid += 1
                    g_rows.append(n)
                guid_map[(kind, s["guid"])] = n["guid"]
                report.append(("spawn", "add", table, e, ",".join(qs), ex,
                               f"LoreWalker guid {s['guid']} -> {n['guid']} map {s['map']} "
                               f"{float(s['position_x']):.1f} {float(s['position_y']):.1f} {float(s['position_z']):.1f}"
                               + ("; " + "; ".join(notes) if notes else "")))
                counts[ex][f"{table} spawn add"] += 1

    # creature_addon and game_event rows of the ported spawns
    old_c = [g for (k, g) in guid_map if k == "c"]
    old_g = [g for (k, g) in guid_map if k == "g"]
    for ids in chunks(old_c):
        for r in lw(f"SELECT * FROM creature_addon WHERE guid IN ({ids})"):
            n = dict(r)
            n["guid"] = guid_map[("c", r["guid"])]
            n["PathId"] = "0"
            if n["mount"] != "0" and int(n["mount"]) not in db2.displays:
                n["mount"] = "0"
            if int(n["emote"]) not in db2.emotes:
                n["emote"] = "0"
            for k in ("aiAnimKit", "movementAnimKit", "meleeAnimKit"):
                if n[k] != "0" and int(n[k]) not in db2.animkits:
                    n[k] = "0"
            if int(n["StandState"]) >= 9:
                n["StandState"] = "0"
            if int(n["AnimTier"]) >= 5:
                n["AnimTier"] = "0"
            if int(n["SheathState"]) >= 3:
                n["SheathState"] = "0"
            if int(n["visibilityDistanceType"]) >= 6:
                n["visibilityDistanceType"] = "0"
            auras = []
            for x in (n["auras"] or "").split():
                if x.isdigit() and int(x) in db2.spells and int(x) not in db2.temporary \
                        and int(x) not in db2.vehicle and x not in auras:
                    auras.append(x)
            n["auras"] = " ".join(auras) or None
            a_rows.append(n)
        for r in lw(f"SELECT * FROM game_event_creature WHERE guid IN ({ids})"):
            if str(abs(int(r["eventEntry"]))) in events:
                ce_rows.append({"eventEntry": r["eventEntry"], "guid": guid_map[("c", r["guid"])]})
    for ids in chunks(old_g):
        for r in lw(f"SELECT * FROM game_event_gameobject WHERE guid IN ({ids})"):
            if str(abs(int(r["eventEntry"]))) in events:
                ge_rows.append({"eventEntry": r["eventEntry"], "guid": guid_map[("g", r["guid"])]})

    # relations migration
    out = ["-- Quest relations ported from LoreWalker: creature/gameobject queststarter and questender rows whose quest and",
           "-- template exist here and that this DB lacked. Generated by contrib/bots/gen_lw_quest_relations.py.",
           "-- Each table deletes exactly the (id, quest) pairs it inserts."]
    if npcflag_fix:
        out.append("")
        for ids in chunks(npcflag_fix):
            out.append(f"UPDATE `creature_template` SET `npcflag` = `npcflag` | {NPC_QUESTGIVER} WHERE `entry` IN ({ids});")
    for t, _, _ in REL_TABLES:
        rows = sorted(add_rel[t], key=lambda r: (int(r["id"]), int(r["quest"])))
        if not rows:
            continue
        out.append("")
        for i in range(0, len(rows), CHUNK):
            part = rows[i:i + CHUNK]
            out.append(f"DELETE FROM `{t}` WHERE (`id`, `quest`) IN (" + ", ".join(f"({r['id']}, {r['quest']})" for r in part) + ");")
        for i in range(0, len(rows), CHUNK):
            part = rows[i:i + CHUNK]
            out.append(f"INSERT INTO `{t}` (`id`, `quest`)\nVALUES " + ", ".join(f"({r['id']}, {r['quest']})" for r in part) + ";")
    Path(a.out_relations).write_text("\n".join(out) + "\n")

    sp = ["-- Spawns of quest givers and enders this DB spawned nowhere, ported from LoreWalker with their creature_addon and",
          "-- game_event rows. Generated by contrib/bots/gen_lw_quest_relations.py.", "",
          f"DELETE FROM `game_event_creature` WHERE `guid` BETWEEN {C_BASE} AND {C_LAST};",
          f"DELETE FROM `creature_addon` WHERE `guid` BETWEEN {C_BASE} AND {C_LAST};",
          f"DELETE FROM `creature` WHERE `guid` BETWEEN {C_BASE} AND {C_LAST};",
          f"DELETE FROM `game_event_gameobject` WHERE `guid` BETWEEN {G_BASE} AND {G_LAST};",
          f"DELETE FROM `gameobject` WHERE `guid` BETWEEN {G_BASE} AND {G_LAST};"]
    if c_rows:
        sp += insert("creature", c_rows, C_COLS)
    if a_rows:
        sp += insert("creature_addon", a_rows, A_COLS)
    if ce_rows:
        sp += insert("game_event_creature", ce_rows, ("eventEntry", "guid"))
    if g_rows:
        sp += insert("gameobject", g_rows, G_COLS)
    if ge_rows:
        sp += insert("game_event_gameobject", ge_rows, ("eventEntry", "guid"))
    Path(a.out_spawns).write_text("\n".join(sp) + "\n")

    lines = ["kind\tresult\ttable\tentry\tquest\texpansion\treason"]
    lines += ["\t".join(map(str, r)) for r in report]
    Path(a.report).write_text("\n".join(lines) + "\n")

    # counts by expansion
    keys = sorted({k for v in counts.values() for k in v})
    exps = [EXPANSIONS[k] for k in sorted(EXPANSIONS)] + ["unknown"]
    tab = ["expansion\t" + "\t".join(keys)]
    for ex in exps:
        if ex in counts:
            tab.append(ex + "\t" + "\t".join(str(counts[ex].get(k, 0)) for k in keys))
    tab.append("total\t" + "\t".join(str(sum(counts[ex].get(k, 0) for ex in counts)) for k in keys))
    Path(a.report).with_suffix(".counts.tsv").write_text("\n".join(tab) + "\n")
    skips = defaultdict(int)
    for r in report:
        if r[1] == "skip":
            skips[(r[2], re.sub(r"LoreWalker guid \d+: |\d+", "N", r[6]))] += 1
    print(f"relations added: " + ", ".join(f"{t} {len(add_rel[t])}" for t, _, _ in REL_TABLES)
          + f"; npcflag |= 2 on {len(npcflag_fix)} templates", file=sys.stderr)
    print(f"spawns added: creature {len(c_rows)} (addon {len(a_rows)}, event {len(ce_rows)}), "
          f"gameobject {len(g_rows)} (event {len(ge_rows)})", file=sys.stderr)
    for (t, k), v in sorted(skips.items(), key=lambda x: -x[1]):
        print(f"  skip {v}\t{t}\t{k}", file=sys.stderr)
    print("\n".join(tab), file=sys.stderr)

    if a.risk:
        newly = {r["quest"] for t in ("creature_queststarter", "gameobject_queststarter") for r in add_rel[t]} - starter_quests_before
        rows = ours(st, "SELECT d.ref_id, s.guide, s.step_order, s.quest_id, d.kind FROM bot_guide_step_defect d "
                        "JOIN bot_guide_step s ON s.id = d.ref_id WHERE d.owner = 'guide' AND d.kind = 'no_starter' "
                        "AND s.action = 'accept'", "characters")
        hit = [r for r in rows if r["quest_id"] in newly]
        Path(a.risk).write_text("step_id\tguide\tstep_order\tquest\n" + "\n".join(
            f"{r['ref_id']}\t{r['guide']}\t{r['step_order']}\t{r['quest_id']}" for r in hit) + "\n")
        print(f"risk: {len(hit)} guide accept rows (no_starter defect) over {len({r['quest_id'] for r in hit})} quests "
              f"in {len({r['guide'] for r in hit})} guides gain a starter; {len(newly)} quests gain their first starter",
              file=sys.stderr)


if __name__ == "__main__":
    main()
