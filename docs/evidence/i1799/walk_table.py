#!/usr/bin/env python3
"""Per-class table of fight walks from the Combat.encounter.walk rows of a slice's bot event database.

usage: walk_table.py DB --run N [--run N ...] [--map M] [--encounter-id E [--pull ID ...]] [--name-like PATTERN ...] [--label L]
       walk_table.py DB --compare --base-run N [...] --run N [...] [--base-db BASE_DB] [the same filters]

A row per class: walks of 10 yd or more, the walks that had a movement ability ready and left it unused (count and
share), the walks that used one, total walk seconds and yards, and the abilities most often left unused. Runs are
pooled. --encounter-id keeps only the walks inside that DungeonEncounter's pulls (opened..ended) of the runs, by each
pull's own players; --pull keeps only the named encounter rows. --compare prints one row per class: the base runs'
shares (ready and none used; any ready ability left unused) and walk seconds per wave against the runs'. --base-db reads
the base runs from another slice's database (an earlier round's archived copy).

--why prints, per class, the reasons the fight_walk rows give for each ready ability left unused (unused_why; rows from
builds that record it).

'owed, none used' (rows from builds that record `owed`): the walks on which some call of the table had at least a ready
row's minimum distance left (the gap or the walk's end for a gap closer or dash, the spline's walk left for a speed row)
and no row was used; the share is of the walks those builds recorded. Rows without the field print '-'. --why adds the
reasons of the owed rows on those walks; --no-call lists, per class, the walks of 10 yd or more with a ready row on which
no layer asked the table (calls 0) by the movement the ticks give (no_ask).
"""
import argparse
import collections
import json
import sqlite3

CLASSES = {1: "Warrior", 2: "Paladin", 3: "Hunter", 4: "Rogue", 5: "Priest", 6: "DeathKnight", 7: "Shaman",
           8: "Mage", 9: "Warlock", 10: "Monk", 11: "Druid", 12: "DemonHunter", 13: "Evoker"}


def collect(con, runs, a):
    marks = ",".join("?" for _ in runs)
    q = ("select t, map, payload, guid from event where subsystem='Combat' and feature='encounter' and type='walk' "
         f"and run_id in ({marks})")
    args = list(runs)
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
        for pid, o, e in con.execute(f"select id, opened_ms, ended_ms from encounter where run_id in ({marks}) and encounter_id=?",
                                     (*runs, a.encounter_id)).fetchall():
            if a.pull and pid not in a.pull:
                continue
            guids = {g for (g,) in con.execute("select guid from encounter_player where encounter=?", (pid,))}
            windows.append((o, e, guids))
    rows = collections.defaultdict(lambda: {"walks": 0, "unused": 0, "idle": 0, "used": 0, "s": 0.0, "yd": 0.0,
                                            "owed_walks": 0, "owed_idle": 0, "why_owed": collections.Counter(),
                                            "no_call": 0, "no_ask": collections.Counter(),
                                            "names": collections.Counter(), "usedn": collections.Counter(),
                                            "why_idle": collections.Counter(), "why_any": collections.Counter()})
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
            reasons = [w.split("@")[0] for w in p.get("unused_why", "").split(",") if w]
            r["why_any"].update(reasons)
            if not p["used"]:
                r["idle"] += 1
                r["why_idle"].update(reasons)
        if p["used"]:
            r["used"] += 1
            r["usedn"].update(p["used"].split(","))
        if "owed" in p:
            r["owed_walks"] += 1
            owed = [n for n in p["owed"].split(",") if n]
            if owed and not p["used"]:
                r["owed_idle"] += 1
                for w in p.get("unused_why", "").split(","):
                    name, _, reason = w.partition(":")
                    if name in owed:
                        r["why_owed"][reason.split("@")[0]] += 1
            if p.get("calls") == 0 and p["ready_unused"]:
                r["no_call"] += 1
                r["no_ask"][p.get("no_ask") or "none"] += 1
    return rows


def owed_share(r):
    return f"{100.0 * r['owed_idle'] / r['owed_walks']:.0f}%" if r.get("owed_walks") else "-"


def table(rows, label):
    tot = {"walks": 0, "unused": 0, "used": 0, "s": 0.0, "yd": 0.0, "owed_walks": 0, "owed_idle": 0}
    print(f"## {label}\n")
    print("| class | walks >=10 yd | ready and unused | share | owed, none used | used one | walk s | walk yd | s per walk | most left unused | most used |")
    print("|---|---|---|---|---|---|---|---|---|---|---|")
    for cls in sorted(rows):
        r = rows[cls]
        for k in tot:
            tot[k] += r[k]
        top = ", ".join(f"{n} {c}" for n, c in r["names"].most_common(3))
        used = ", ".join(f"{n} {c}" for n, c in r["usedn"].most_common(3))
        print(f"| {cls} | {r['walks']} | {r['unused']} | {100.0 * r['unused'] / r['walks']:.0f}% | {owed_share(r)} | {r['used']} | {r['s']:.0f} | "
              f"{r['yd']:.0f} | {r['s'] / r['walks']:.2f} | {top} | {used} |")
    if tot["walks"]:
        print(f"| all | {tot['walks']} | {tot['unused']} | {100.0 * tot['unused'] / tot['walks']:.0f}% | {owed_share(tot)} | {tot['used']} | "
              f"{tot['s']:.0f} | {tot['yd']:.0f} | {tot['s'] / tot['walks']:.2f} | | |")


def why(rows, label):
    print(f"## {label}\n")
    print("| class | walks | ready, none used | reasons (ready, none used) | reasons (any ready left unused) | owed, none used | reasons (owed rows) |")
    print("|---|---|---|---|---|---|---|")
    for cls in sorted(rows):
        r = rows[cls]
        if not r["unused"]:
            continue
        idle = ", ".join(f"{n} {c}" for n, c in r["why_idle"].most_common(6))
        anyr = ", ".join(f"{n} {c}" for n, c in r["why_any"].most_common(6))
        owed = ", ".join(f"{n} {c}" for n, c in r["why_owed"].most_common(6))
        print(f"| {cls} | {r['walks']} | {r['idle']} | {idle} | {anyr} | {r['owed_idle']} | {owed} |")


def no_call(rows, label):
    print(f"## {label}\n")
    print("| class | walks | calls 0 with a ready row | the ticks' movement (no_ask) |")
    print("|---|---|---|---|")
    for cls in sorted(rows):
        r = rows[cls]
        if r["no_call"]:
            ask = "; ".join(f"[{n}] {c}" for n, c in r["no_ask"].most_common(6))
            print(f"| {cls} | {r['walks']} | {r['no_call']} | {ask} |")


def compare(base, after, nbase, nafter, label):
    print(f"## {label}\n")
    print("| class | walks per wave before / after | ready, none used before | after | owed, none used after | any ready left unused before | after | walk s per wave before | after | change | s per walk before | after |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|")
    zero = {"walks": 0, "unused": 0, "idle": 0, "s": 0.0, "owed_walks": 0, "owed_idle": 0}
    tb = dict(zero)
    ta = dict(zero)
    for cls in sorted(set(base) | set(after)):
        b = base.get(cls, zero)
        f = after.get(cls, zero)
        for k in tb:
            tb[k] += b[k]
            ta[k] += f[k]
        print(row(cls, b, f, nbase, nafter))
    print(row("all", tb, ta, nbase, nafter))


def row(cls, b, f, nbase, nafter):
    def share(r, key="unused"):
        return f"{100.0 * r[key] / r['walks']:.0f}%" if r["walks"] else "-"

    def per(r):
        return f"{r['s'] / r['walks']:.2f}" if r["walks"] else "-"

    sb = b["s"] / nbase
    sa = f["s"] / nafter
    change = f"{100.0 * (sa - sb) / sb:+.0f}%" if sb else "-"
    return (f"| {cls} | {b['walks'] / nbase:.0f} / {f['walks'] / nafter:.0f} | {share(b, 'idle')} | {share(f, 'idle')} | {owed_share(f)} | {share(b)} | {share(f)} | {sb:.0f} | {sa:.0f} | "
            f"{change} | {per(b)} | {per(f)} |")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("--run", type=int, action="append", required=True, help="a worldserver run id (repeatable: pooled)")
    ap.add_argument("--base-run", type=int, action="append", help="with --compare: the baseline run ids")
    ap.add_argument("--compare", action="store_true")
    ap.add_argument("--base-waves", type=int, help="with --compare: the waves the base runs hold (default: one per run)")
    ap.add_argument("--waves", type=int, help="with --compare: the waves the runs hold (default: one per run)")
    ap.add_argument("--map", type=int)
    ap.add_argument("--encounter-id", type=int)
    ap.add_argument("--pull", type=int, action="append", help="an encounter table row id; with --encounter-id, the pulls kept")
    ap.add_argument("--name-like", action="append", help="only bots whose name matches this SQL LIKE pattern (repeatable)")
    ap.add_argument("--label", default="")
    ap.add_argument("--base-db", help="with --compare: the database the base runs are read from (default: DB)")
    ap.add_argument("--why", action="store_true", help="per class, the reasons ready abilities stayed unused")
    ap.add_argument("--no-call", action="store_true", help="per class, the walks with a ready row no layer asked the table on")
    a = ap.parse_args()
    con = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    if a.why:
        why(collect(con, a.run, a), a.label)
    elif a.no_call:
        no_call(collect(con, a.run, a), a.label)
    elif a.compare:
        base_con = sqlite3.connect(f"file:{a.base_db}?mode=ro", uri=True) if a.base_db else con
        compare(collect(base_con, a.base_run, a), collect(con, a.run, a), a.base_waves or len(a.base_run), a.waves or len(a.run), a.label)
    else:
        table(collect(con, a.run, a), a.label)


if __name__ == "__main__":
    main()
