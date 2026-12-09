#!/usr/bin/env python3
"""Compare encounter reports (`telemetry <slice> encounter <id> --wcl --json`) with the Warcraft Logs raid finder medians.

usage: compare.py <wcl-abilities-lfr.json> <wcl-damage-taken-lfr.json> <encounter.json>...

Per pull: raid damage taken per second against the encounter's median (pass 0.5x-1.5x), each of the encounter's top 5
Warcraft Logs abilities by damage taken against its median rate (pass 0.33x-3x; a Melee row is every unit's melee),
and deaths against the Warcraft Logs p75. Rates are the report's `amount` (after absorbs) over the pull's duration.
"""
import json
import sys


def main(argv):
    if len(argv) < 4:
        print(__doc__)
        return 2
    abilities = json.load(open(argv[1]))
    totals = json.load(open(argv[2]))
    passed_all = True
    for path in argv[3:]:
        report = json.load(open(path))
        enc = report["encounter"]
        eid = str(enc["encounter_id"])
        secs = enc["duration_s"]
        ref = totals[eid]
        taken = sum(row["amount"] for row in report["taken"])
        dtps = taken / secs
        deaths = len(report["deaths"])
        ok_dtps = 0.5 <= dtps / ref["dtps"] <= 1.5
        ok_deaths = deaths <= ref["deaths_p75"]
        print(f"== pull {enc['id']} {enc['name']} ({eid}) {enc['result']} {secs:.1f} s")
        print(f"   raid damage taken per second {dtps:,.0f} vs median {ref['dtps']:,.0f}: {dtps / ref['dtps']:.2f}x {'PASS' if ok_dtps else 'FAIL'}")
        print(f"   deaths {deaths} vs p75 {ref['deaths_p75']}: {'PASS' if ok_deaths else 'FAIL'}")
        ok_abilities = True
        print(f"   {'spell':>8}  {'ability':28} {'bots/s':>9} {'median/s':>9} {'ratio':>6}  verdict")
        for row in abilities[eid]["taken"][:5]:
            spell = row["spell"]
            if spell == 1:
                amount = sum(a["amount"] for a in report["abilities"] if a["spell"] == 0)
            else:
                amount = sum(a["amount"] for a in report["abilities"] if a["spell"] == spell)
            rate = amount / secs
            ratio = rate / row["rate"] if row["rate"] else 0.0
            ok = 0.33 <= ratio <= 3.0
            ok_abilities &= ok
            print(f"   {spell:>8}  {row['name'][:28]:28} {rate:>9,.0f} {row['rate']:>9,.0f} {ratio:>6.2f}  {'PASS' if ok else 'FAIL'}")
        verdict = ok_dtps and ok_deaths and ok_abilities and enc["result"] == "kill"
        passed_all &= verdict
        print(f"   pull verdict: {'PASS' if verdict else 'FAIL'}")
    return 0 if passed_all else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
