#!/usr/bin/env bash
# Item 1006 run 2: the island recovery's rows for Sarsam (guid 19) in the slice's bot event log, this boot.
# Usage: run2-counts.sh [events.sqlite] [since_id]
set -euo pipefail
db=${1:-stacks/active/slice-i1006/logs/worldserver/bots-events.sqlite}
since=${2:-7500}
q() { sqlite3 -readonly "$db" "$1"; }
echo "island_recovery by method/hearth_skip:"
q "SELECT json_extract(payload,'\$.method'), json_extract(payload,'\$.hearth_skip'), count(*) FROM event WHERE guid=19 AND id>$since AND feature='executor' AND type='island_recovery' GROUP BY 1,2"
echo "trip_close outcomes:"
q "SELECT json_extract(payload,'\$.outcome'), count(*) FROM event WHERE guid=19 AND id>$since AND feature='executor' AND type='trip_close' GROUP BY 1"
echo "fired watchdog by island verdict (all bots):"
q "SELECT json_extract(payload,'\$.island'), count(*), min(json_extract(payload,'\$.island_us')), max(json_extract(payload,'\$.island_us')) FROM event WHERE id>$since AND type='watchdog' AND json_extract(payload,'\$.change')='fired' GROUP BY 1"
echo "quest 28727 objective / step 32 done:"
q "SELECT id, subsystem||'.'||feature||'.'||type, round(x,1), round(y,1), round(z,1) FROM event WHERE guid=19 AND id>$since AND ((type='objective' AND json_extract(payload,'\$.quest')=28727) OR (feature='step' AND type='done' AND json_extract(payload,'\$.step')=32))"
echo "Travel.underworld.recovered:"
q "SELECT count(*) FROM event WHERE id>$since AND feature='underworld' AND type='recovered'"
