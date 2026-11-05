#!/usr/bin/env bash
# Item 705 acceptance (14222 Last Stand, druid + hunter): reads the slice's bot telemetry.
# Usage: acceptance.sh <slice> [since-utc]
#   since = the boot carrying both the revive and the gear fix (default 2026-11-05 20:07:09).
# Bots: Wgdruidb/Wghuntb (fresh, quested naturally to 115 on the unchanged build = the counterfactual,
# then carried onto the fixed boots) and Wgdruidc/Wghuntc (fresh, quested naturally on the fixed boots).
set -euo pipefail
S="${1:?slice}"; SINCE="${2:-2026-11-05 20:07:09}"
ROOT="$(cd "$(dirname "$0")/../../../../../../.." && pwd)"
DB="$ROOT/stacks/active/$S/logs/worldserver/bots-events.sqlite"
q() { sqlite3 -readonly "$DB" "$1"; }
T="(strftime('%s','$SINCE')*1000)"
fail=0
row() { printf '%-64s %s\n' "$1" "$2"; }
for bot in Wgdruidb Wghuntb Wgdruidc Wghuntc; do
  n=$(q "SELECT count(*) FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='$bot' AND e.type='turned_in' AND json_extract(e.payload,'\$.quest')=14222 AND e.t>$T")
  s=$(q "SELECT count(*) FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='$bot' AND e.type='failed' AND json_extract(e.payload,'\$.step')=115 AND e.t>$T")
  f=$(q "SELECT coalesce(max(json_extract(e.payload,'\$.step')),0) FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='$bot' AND e.type='turned_in'")
  row "$bot: turned_in 14222 / failed at 115 (fixed) / furthest step" "$n / $s / $f"
  [ "$s" -eq 0 ] || fail=1
done
for cls in druid hunt; do
  n=$(q "SELECT count(DISTINCT b.name) FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name LIKE 'Wg${cls}%' AND e.type='turned_in' AND json_extract(e.payload,'\$.quest')=14222 AND e.t>$T")
  row "fresh Worgen ${cls} bots that turned_in 14222 (fixed)" "$n"; [ "$n" -ge 1 ] || fail=1
done
for qid in 14375 14313; do
  n=$(q "SELECT count(DISTINCT b.name) FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name LIKE 'Wg%' AND e.type='turned_in' AND json_extract(e.payload,'\$.quest')=$qid AND e.t>$T")
  row "Worgen bots that turned_in $qid (fixed, static Genn)" "$n"; [ "$n" -ge 1 ] || fail=1
done
[ $fail -eq 0 ] && echo "acceptance: pass" || echo "acceptance: fail"
