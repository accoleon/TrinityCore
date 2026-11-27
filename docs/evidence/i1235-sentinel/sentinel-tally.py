#!/usr/bin/env python3
"""Item 1235: per Sentinel of Winter fight (one per instance), each ability's events vs. landed casts, from the
scripts.nalorakk lines in Server.log, plus the Glacial Torment damage-over-time 1235549 damage rows from the bot
event log over the fight's window.
Usage: sentinel-tally.py <Server.log> <bots-events.sqlite> [--since-ms T]"""
import collections
import json
import re
import sqlite3
import sys

LINE = re.compile(r"^INFO \[(\d+)\] Sentinel of Winter \S+(?: instance (\d+))?: (.*)$")
EVENT = re.compile(r"event (Glacial Torment|Raging Squall|Shattering Frostspike|Frozen Tempest) spell (\d+) result (\d+)")
CAST = re.compile(r"spell cast (\d+) ")
GT_SEL = re.compile(r"Glacial Torment 1235548 selected (\d+) targets")
GT_HIT = re.compile(r"Glacial Torment 1235548 hit (\S+), damage over time 1235549 result (\d+)")
VICTIM = re.compile(r"victim (\S+) dist")
NAMES = {"Glacial Torment": 1235548, "Raging Squall": 1235623, "Shattering Frostspike": 1235783, "Frozen Tempest": 1235656}


def main(argv):
    log, db = argv[1], argv[2]
    since = int(argv[argv.index("--since-ms") + 1]) if "--since-ms" in argv else 0
    fights = collections.OrderedDict()
    for raw in open(log, errors="replace"):
        m = LINE.match(raw.rstrip("\n"))
        if not m:
            continue
        gt, inst, rest = int(m.group(1)), int(m.group(2) or 0), m.group(3)
        f = fights.setdefault(inst, {"first": gt, "last": gt, "events": collections.Counter(), "refused": collections.Counter(),
                                     "cast": collections.Counter(), "gt_selected": [], "gt_hits": 0, "names": set(), "refusals": []})
        f["last"] = gt
        if (e := EVENT.search(rest)):
            f["events"][e.group(1)] += 1
            if e.group(3) != "0":
                f["refused"][e.group(1)] += 1
                f["refusals"].append(f"{e.group(1)} result {e.group(3)} at +{(gt - f['first']) / 1000:.1f}s")
        if (c := CAST.search(rest)):
            f["cast"][int(c.group(1))] += 1
        if (s := GT_SEL.search(rest)):
            f["gt_selected"].append(int(s.group(1)))
        if (h := GT_HIT.search(rest)):
            f["gt_hits"] += h.group(2) == "0"
            f.setdefault("first_hit", (gt, h.group(1)))
            f["names"].add(h.group(1))
        if (v := VICTIM.search(rest)):
            f["names"].add(v.group(1))

    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    bots = dict(con.execute("SELECT name, guid FROM bot"))
    # Game time (ms since the worldserver started) -> unix ms: the earliest Glacial Torment hit line and that
    # target's first 1235549 damage row after --since-ms (written in the same tick as the application).
    offset = None
    for inst, f in fights.items():
        if f.get("first_hit"):
            gt, name = f["first_hit"]
            r = con.execute("SELECT MIN(t) FROM event WHERE feature='damage' AND type='taken' AND guid=? AND t>=? "
                            "AND payload LIKE '%\"spell\":1235549,%'", (bots.get(name), since)).fetchone()
            if r and r[0]:
                offset = r[0] - gt
            break
    print(f"game time -> unix offset {offset}")
    print("instance | tank | fight s | GT events/refused/cast/landed casts (targets hit) | GT dot rows (not miss) | "
          "Raging Squall ev/cast | Frostspike ev/cast | Frozen Tempest ev/cast | refusals")
    for inst, f in fights.items():
        tank = next((n for n in sorted(f["names"]) if n.startswith("Cotank")), "?")
        landed = sum(1 for n in f["gt_selected"] if n > 0)
        rows = notmiss = 0
        gids = [bots[n] for n in f["names"] if n in bots]
        if gids and offset is not None:
            q = ",".join("?" * len(gids))
            for (p,) in con.execute(
                    f"SELECT payload FROM event WHERE feature='damage' AND type='taken' AND guid IN ({q}) AND t BETWEEN ? AND ? "
                    f"AND payload LIKE '%\"spell\":1235549,%'", (*gids, f["first"] + offset - 2000, f["last"] + offset + 30000)):
                rows += 1
                notmiss += json.loads(p).get("outcome") != "miss"
        ev = f["events"]
        print(f"{inst} | {tank} | {(f['last'] - f['first']) / 1000:.0f} | {ev['Glacial Torment']}/{f['refused']['Glacial Torment']}/"
              f"{f['cast'][1235548]}/{landed} ({f['gt_hits']}) | {rows} ({notmiss}) | "
              f"{ev['Raging Squall']}/{f['cast'][1235623]} | {ev['Shattering Frostspike']}/{f['cast'][1235783]} | "
              f"{ev['Frozen Tempest']}/{f['cast'][1235656]} | {'; '.join(f['refusals']) or '-'}")


if __name__ == "__main__":
    main(sys.argv)


def other_bosses(log):
    """The Hoardmonger's ability events per instance and Nalorakk's Echoing Maul / Forceful Roar results (its lines
    carry no instance id), each split into cast (result 0) and refused (any other SpellCastResult)."""
    hoard = re.compile(r"^INFO \[\d+\] The Hoardmonger \S+ instance (\d+): event (\S+(?: \S+)?) spell \d+ result (\d+) \| stunned (\d)")
    nal = re.compile(r"^INFO \[\d+\] Nalorakk: (Echoing Maul|Forceful Roar) \d+ .*result (\d+)")
    per = collections.defaultdict(collections.Counter)
    nals = collections.Counter()
    for raw in open(log, errors="replace"):
        if (m := hoard.match(raw)):
            per[int(m.group(1))][(m.group(2), "cast" if m.group(3) == "0" else f"refused {m.group(3)} stunned {m.group(4)}")] += 1
        elif (m := nal.match(raw)):
            nals[(m.group(1), "cast" if m.group(2) == "0" else f"refused {m.group(2)}")] += 1
    print("The Hoardmonger events per instance (ability, outcome: count):")
    for inst in sorted(per):
        print(f"  {inst}: " + ", ".join(f"{a} {o}: {n}" for (a, o), n in sorted(per[inst].items())))
    print("Nalorakk events, all instances: " + (", ".join(f"{a} {o}: {n}" for (a, o), n in sorted(nals.items())) or "none"))


if __name__ == "__main__" and "--others" in sys.argv:
    other_bosses(sys.argv[1])
