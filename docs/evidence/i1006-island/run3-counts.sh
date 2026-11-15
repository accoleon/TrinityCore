#!/usr/bin/env bash
# Item 1006 run 3: the island recovery's rows for Sarsam (guid 19) in the slice's bot event log, after an event id.
# Usage: run3-counts.sh [events.sqlite] [since_id]
set -euo pipefail
db=${1:-stacks/active/slice-i1006/logs/worldserver/bots-events.sqlite}
since=${2:-9519}
q() { sqlite3 -readonly "$db" "$1"; }
echo "fired watchdog rows (Sarsam): id|verdict|searched_before|searched|edges_before|reload|grids|reload_skip|edges_after|missing_tile_edges|can_recover|first_us|us"
q "SELECT id, json_extract(payload,'\$.island'), json_extract(payload,'\$.island_searched_before'), json_extract(payload,'\$.island_searched'),
  json_extract(payload,'\$.island_edges_before'), json_extract(payload,'\$.island_reload'), json_extract(payload,'\$.island_reload_grids'),
  json_extract(payload,'\$.island_reload_skip'), json_extract(payload,'\$.island_edges_after'), json_extract(payload,'\$.island_missing_tile_edges'),
  json_extract(payload,'\$.island_can_recover'), json_extract(payload,'\$.island_first_us'), json_extract(payload,'\$.island_us')
  FROM event WHERE guid=19 AND id>$since AND type='watchdog' AND json_extract(payload,'\$.change')='fired' ORDER BY id"
echo "fired watchdog by island verdict (all bots): verdict|n|min_us|max_us"
q "SELECT json_extract(payload,'\$.island'), count(*), min(json_extract(payload,'\$.island_us')), max(json_extract(payload,'\$.island_us')) FROM event WHERE id>$since AND type='watchdog' AND json_extract(payload,'\$.change')='fired' GROUP BY 1"
echo "island_recovery rows: id|method|hearth_skip|moved|outcome|from|landed"
q "SELECT id, json_extract(payload,'\$.method'), json_extract(payload,'\$.hearth_skip'), json_extract(payload,'\$.moved'), json_extract(payload,'\$.outcome'),
  printf('%.1f,%.1f,%.1f', json_extract(payload,'\$.from_x'), json_extract(payload,'\$.from_y'), json_extract(payload,'\$.from_z')),
  printf('%.1f,%.1f,%.1f', json_extract(payload,'\$.landed_x'), json_extract(payload,'\$.landed_y'), json_extract(payload,'\$.landed_z'))
  FROM event WHERE guid=19 AND id>$since AND feature='executor' AND type='island_recovery' ORDER BY id"
echo "island_recovery by method/hearth_skip:"
q "SELECT json_extract(payload,'\$.method'), json_extract(payload,'\$.hearth_skip'), count(*) FROM event WHERE guid=19 AND id>$since AND feature='executor' AND type='island_recovery' GROUP BY 1,2"
echo "trip_close outcomes (Sarsam): id|trip_no|outcome|detail"
q "SELECT id, json_extract(payload,'\$.trip_no'), json_extract(payload,'\$.outcome'), substr(json_extract(payload,'\$.detail'),1,160) FROM event WHERE guid=19 AND id>$since AND feature='executor' AND type='trip_close' AND json_extract(payload,'\$.outcome') IN ('island_recovery','hop_failed') ORDER BY id"
echo "trip_close outcome counts:"
q "SELECT json_extract(payload,'\$.outcome'), count(*) FROM event WHERE guid=19 AND id>$since AND feature='executor' AND type='trip_close' GROUP BY 1"
echo "quest 28727 objective / step 32 done / Guide.step.failed / Pool.park.parked:"
q "SELECT id, subsystem||'.'||feature||'.'||type, round(x,1), round(y,1), round(z,1) FROM event WHERE guid=19 AND id>$since AND ((type='objective' AND json_extract(payload,'\$.quest')=28727) OR (feature='step' AND type='done' AND json_extract(payload,'\$.step')=32) OR (feature='step' AND type='failed') OR (feature='park' AND type='parked'))"
