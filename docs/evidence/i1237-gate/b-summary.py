#!/usr/bin/env python3
"""Item 1219 phase B: one line per finder run from tally.py --json (same directory), then the totals.
Usage: b-summary.py <bots-events.sqlite> --since-ms T [--until-ms T]"""
import json
import os
import subprocess
import sys

here = os.path.dirname(os.path.abspath(__file__))
runs = json.loads(subprocess.run([sys.executable, "-I", os.path.join(here, "tally.py")] + sys.argv[1:] + ["--json"],
                                 capture_output=True, text=True, check=True).stdout)
print("group | instance | tank | ended_by | done | seconds | deaths | wipes | gate uses | ooc strung-out s | gave_up | failed checks")
ok = 0
for r in runs:
    e = r["end"] or {}
    tank = next((m for m in r["members"] if "tank" in m), "?")
    fails = [k for k, v in r["verdict"].items() if not v]
    ok += not fails
    print(f"{r['group']} | {r['instance_id']} | {tank} | {e.get('ended_by')} | {e.get('done')}/{e.get('total')} | {e.get('seconds')} | "
          f"{e.get('deaths')} | {e.get('wipes')} | {r['gate_uses']} | {r['strung_out_ooc_seconds']} | {len(r['gave_up'])} | "
          f"{','.join(fails) or '-'}")
print(f"runs {len(runs)}, all checks pass {ok}")
