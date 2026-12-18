#!/usr/bin/env python3
"""Per-class table of fight walks from the Combat.encounter.walk rows of a slice's bot event database.

usage: walk_table.py DB --run N [--map M] [--encounter-id E] [--name-like PATTERN ...] [--label L]

A row per class: walks of 10 yd or more, the walks that had a movement ability ready and left it unused (count and
share), the walks that used one, total walk seconds and yards, and the abilities most often left unused.
--encounter-id keeps only the walks inside that DungeonEncounter's pulls (opened..ended) of the run, by the pull's own
players; --pull keeps only the named encounter rows.
"""
import argparse
import collections
import json
import sqlite3

CLASSES = {1: "Warrior", 2: "Paladin", 3: "Hunter", 4: "Rogue", 5: "Priest", 6: "DeathKnight", 7: "Shaman",
           8: "Mage", 9: "Warlock", 10: "Monk", 11: "Druid", 12: "DemonHunter", 13: "Evoker"}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("--run", type=int, required=True)
    ap.add_argument("--map", type=int)
    ap.add_argument("--encounter-id", type=int)
    ap.add_argument("--pull", type=int, action="append", help="an encounter table row id; with --encounter-id, the pulls kept")
    ap.add_argument("--name-like", action="append", help="only bots whose name matches this SQL LIKE pattern (repeatable)")
    ap.add_argument("--label", default="")
    a = ap.parse_args()
    con = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    q = "select t, map, payload from event where subsystem='Combat' and feature='encounter' and type='walk' and run_id=?"
    args = [a.run]
    if a.map:
        q += " and map=?"
        args.append(a.map)
    if a.name_like:
        q += " and guid in (select guid from bot where " + " or ".join("name like ?" for _ in a.name_like) + ")"
        args += a.name_like
    windows = None
    if a.encounter_id:
        # Each pull's window holds only that pull's own players: pulls of concurrent copies overlap in time.
        windows = []
        for pid, o, e in con.execute("select id, opened_ms, ended_ms from encounter where run_id=? and encounter_id=?",
                                     (a.run, a.encounter_id)).fetchall():
            if a.pull and pid not in a.pull:
                continue
            guids = {g for (g,) in con.execute("select guid from encounter_player where encounter=?", (pid,))}
            windows.append((o, e, guids))
    rows = collections.defaultdict(lambda: {"walks": 0, "unused": 0, "used": 0, "s": 0.0, "yd": 0.0,
                                            "names": collections.Counter(), "usedn": collections.Counter()})
    q = q.replace("select t, map, payload", "select t, map, payload, guid")
    for t, _map, payload, guid in con.execute(q, args):
        if windows is not None and not any(o <= t <= e and guid in g for o, e, g in windows):
            continue
        p = json.loads(payload)
        r = rows[CLASSES.get(p["class"], str(p["class"]))]
        r["walks"] += 1
        r["s"] += p["walk_s"]
        r["yd"] += p["walk_yd"]
        if p["ready_unused"]:
            r["unused"] += 1
            r["names"].update(p["ready_unused"].split(","))
        if p["used"]:
            r["used"] += 1
            r["usedn"].update(p["used"].split(","))
    tot = {"walks": 0, "unused": 0, "used": 0, "s": 0.0, "yd": 0.0}
    print(f"## {a.label}\n")
    print("| class | walks >=10 yd | ready and unused | share | used one | walk s | walk yd | s per walk | most left unused | most used |")
    print("|---|---|---|---|---|---|---|---|---|---|")
    for cls in sorted(rows):
        r = rows[cls]
        for k in tot:
            tot[k] += r[k]
        top = ", ".join(f"{n} {c}" for n, c in r["names"].most_common(3))
        used = ", ".join(f"{n} {c}" for n, c in r["usedn"].most_common(3))
        print(f"| {cls} | {r['walks']} | {r['unused']} | {100.0 * r['unused'] / r['walks']:.0f}% | {r['used']} | {r['s']:.0f} | "
              f"{r['yd']:.0f} | {r['s'] / r['walks']:.2f} | {top} | {used} |")
    if tot["walks"]:
        print(f"| all | {tot['walks']} | {tot['unused']} | {100.0 * tot['unused'] / tot['walks']:.0f}% | {tot['used']} | "
              f"{tot['s']:.0f} | {tot['yd']:.0f} | {tot['s'] / tot['walks']:.2f} | | |")


if __name__ == "__main__":
    main()
