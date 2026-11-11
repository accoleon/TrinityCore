#!/usr/bin/env python3
"""Item 791 observable 2-4 reader: one bot's Guide.step.open / Guide.step.jump events on one guide, from
`telemetry <slice> timeline <bot> --utc --kind '^Guide\\.step\\.(open|jump)$' --json --limit 0` on stdin.

Args: GUIDE_SUFFIX SINCE_UTC LO HI [FORBIDDEN_QUEST_IDS_CSV]
Prints every open (time, row, step_order, action, quest, opened) after SINCE_UTC, then:
  regressions = opens whose step_order is below the highest step_order opened before it
  out_of_band = opens whose step_order is outside LO..HI
  forbidden   = opens naming a quest in FORBIDDEN_QUEST_IDS
"""
import json
import sys

suffix, since, lo, hi = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
forbidden = {int(q) for q in sys.argv[5].split(",")} if len(sys.argv) > 5 and sys.argv[5] else set()
rows = json.load(sys.stdin)
high = -1
regress, band, bad = [], [], []
opens = 0
for r in rows:
    p = r.get("payload") or {}
    if isinstance(p, str):
        p = json.loads(p)
    t = r.get("time") or ""
    if not p.get("guide", "").endswith(suffix) or t < since:
        continue
    kind = r.get("event") or r.get("type") or ""
    if p.get("step") is None:  # a jump event
        print(f"{t}  JUMP zygor_step {p.get('zygor_step')} -> row {p.get('to_step')} ({p.get('why')}, label {p.get('label')!r})")
        continue
    opens += 1
    zs, q = p.get("zygor_step"), p.get("quest_id") or 0
    print(f"{t}  open row {p.get('step'):>4} step_order {zs:>4} {p.get('action', ''):<10} quest {q}")
    if zs < high:
        regress.append((t, zs, high))
    high = max(high, zs)
    if not lo <= zs <= hi:
        band.append((t, zs))
    if q in forbidden:
        bad.append((t, zs, q))
print(f"opens={opens} max_step_order={high} regressions={len(regress)} out_of_band={len(band)} forbidden_quests={len(bad)}")
for x in regress + band + bad:
    print("  !", x)
