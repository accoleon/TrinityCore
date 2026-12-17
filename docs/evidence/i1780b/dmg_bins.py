#!/usr/bin/env python3
"""Raid damage per bin from the encounter's opening, median over the pulls of each boss (item 1780).

usage: dmg_bins.py <bots-events.sqlite> [--bin S] [--to S] [--by-spec]

The raid's Combat.damage.done amounts (pets included) per bin of S seconds (default 2) out to --to seconds (default 40),
millions, the median over the pulls of each boss; --by-spec adds the median damage per spec over the same span.
"""
import sqlite3
import statistics
import sys
from collections import defaultdict

NAMES = {3470: "Nek'zali", 3421: "Twin Fangs"}


def main():
    path = sys.argv[1]
    bin_s = float(sys.argv[sys.argv.index("--bin") + 1]) if "--bin" in sys.argv else 2.0
    to_s = float(sys.argv[sys.argv.index("--to") + 1]) if "--to" in sys.argv else 40.0
    db = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    bins = int(to_s / bin_s)
    per = defaultdict(list)
    spec_per = defaultdict(lambda: defaultdict(list))
    for eid, enc, opened in db.execute("select id, encounter_id, opened_ms from encounter where encounter_id in (3470,3421)"):
        players = db.execute("select guid, spec from encounter_player where encounter=?", (eid,)).fetchall()
        gl = ",".join(str(p[0]) for p in players)
        spec = dict(players)
        row = [0.0] * bins
        by_spec = defaultdict(float)
        for g, t, amount in db.execute(
                f"select guid, t, json_extract(payload,'$.amount') from event where guid in ({gl}) and subsystem='Combat' and"
                " feature='damage' and type='done' and t >= ? and t < ?", (opened, opened + int(to_s * 1000))):
            row[int((t - opened) / 1000.0 / bin_s)] += (amount or 0) / 1e6
            by_spec[spec.get(g)] += (amount or 0) / 1e6
        per[enc].append(row)
        for s, v in by_spec.items():
            spec_per[enc][s].append(v)
    for enc, rows in per.items():
        med = [statistics.median(r[i] for r in rows) for i in range(bins)]
        print(f"{NAMES[enc]} ({len(rows)} pulls), median M per {bin_s:g} s bin from the opening:")
        print("  " + " ".join(f"{i * bin_s:>5g}" for i in range(bins)))
        print("  " + " ".join(f"{v:5.1f}" for v in med))
        if "--by-spec" in sys.argv:
            for s, vs in sorted(spec_per[enc].items(), key=lambda kv: str(kv[0])):
                print(f"  spec {s}: median {statistics.median(vs):6.1f} M over 0-{to_s:g} s (n {len(vs)})")


if __name__ == "__main__":
    main()
