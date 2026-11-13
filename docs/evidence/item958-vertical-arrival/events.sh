#!/usr/bin/env bash
# item 958: the events-DB reads behind tests T1-T6 (slice-i958 bots-events.sqlite, bot Halsey, map 654).
# usage: events.sh [db] [first event id of the final run]
f=${1:-$HOME/wowmidnight/stacks/active/slice-i958/logs/worldserver/bots-events.sqlite}
since=${2:-0}
q() { echo "== $1"; sqlite3 -readonly -header "$f" "$1"; }
q "SELECT e.id, e.feature, e.type, json_extract(e.payload,'$.mode') AS mode, json_extract(e.payload,'$.outcome') AS outcome, json_extract(e.payload,'$.link') AS link, round(e.x,1) x, round(e.y,1) y, round(e.z,1) z FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='Halsey' AND e.map=654 AND e.id>=$since AND ((e.feature='moveto' AND e.type IN ('start','result')) OR (e.feature='navlink' AND e.type='cross')) ORDER BY e.id"
q "SELECT count(*) AS results_arrived_z_lt_5 FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='Halsey' AND e.map=654 AND e.id>=$since AND e.feature='moveto' AND e.type='result' AND json_extract(e.payload,'$.outcome')='arrived' AND e.z<5"
