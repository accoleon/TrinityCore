#!/usr/bin/env python3
"""Per pull (`telemetry <slice> encounter N --json`): kill time, deaths, raid damage per second, each damage spec's dps,
active time and vs_ref against the Warcraft Logs raid finder spec median of the same encounter, and the raid's share of
the summed spec medians of its roster. The spec medians come from REF.json (a pull read with --wcl) when a pull's own
report has none (the Warcraft Logs API was rate-limited).
Usage: spec_summary.py REF.json PULL.json [...]"""
import json, statistics, sys
ref = {}
for r in json.load(open(sys.argv[1]))['damage']:
    if r.get('ref_dps'):
        ref[r['spec']] = r['ref_dps']
for path in sys.argv[2:]:
    d = json.load(open(path))
    e = d['encounter']
    dur = e['duration_s']
    rows = d['damage']
    total = sum(r['amount'] for r in rows)
    summed = sum(ref.get(r['spec'], 0) for r in rows)
    deaths = [(x.get('player'), x.get('ability') or x.get('spell_name') or x.get('killing_blow')) for x in d.get('deaths', [])]
    print(f"pull {e['id']} ({e['result']}, {dur:.1f} s): raid dps {total / dur / 1e6:.2f} M, raid / summed spec medians "
          f"{total / dur / summed:.2f} ({summed / 1e6:.2f} M), deaths {len(deaths)} {deaths}")
    for r in sorted(rows, key=lambda r: -r['dps']):
        rd = ref.get(r['spec'])
        print(f"  {r['player']:<11} {r['spec']:<22} {r['role']:<6} dps {r['dps']:>8.0f} active {r['active']:5.1f}% "
              f"vs_ref {r['dps'] / rd if rd else float('nan'):5.2f}")
