#!/usr/bin/env bash
# Item 826 acceptance queries over the slice's bots-events.sqlite (all runs on the steering build).
# usage: acceptance.sh <bots-events.sqlite> <first run_id on the steering build>
set -euo pipefail
E=$1; R=$2
q() { echo "-- $1"; sqlite3 -readonly -header -column "$E" "$2"; echo; }
LEG="run_id>=$R AND subsystem='Travel' AND feature='steer' AND type='leg'"
q "runs" "SELECT run_id, build FROM run WHERE run_id>=$R"
q "1. staged bots: legs with dst_shortcut=dest_tile" "SELECT run_id, guid, (SELECT name FROM bot b WHERE b.guid=e.guid) name, count(*) legs, round(min(json_extract(payload,'\$.dst_x')),2) dst_x, round(min(json_extract(payload,'\$.dst_y')),2) dst_y FROM event e WHERE $LEG AND guid IN (7,160) AND json_extract(payload,'\$.dst_shortcut')='dest_tile' GROUP BY run_id, guid"
q "2. legs total, shortcut legs (path_type & 24)" "SELECT count(*) legs, coalesce(sum((json_extract(payload,'\$.path_type') & 24) != 0),0) shortcut FROM event WHERE $LEG"
q "3. longest leg, 2D yd" "SELECT round(max(sqrt((x-json_extract(payload,'\$.leg_x'))*(x-json_extract(payload,'\$.leg_x'))+(y-json_extract(payload,'\$.leg_y'))*(y-json_extract(payload,'\$.leg_y')))),2) max_leg_yd FROM event WHERE $LEG"
q "4. staged hops: hop_done ms, legs, sum path_len" "SELECT h.run_id, h.guid, json_extract(h.payload,'\$.trip_no') trip, json_extract(h.payload,'\$.hop') hop, json_extract(h.payload,'\$.ms') ms, (SELECT count(*) FROM event l WHERE l.run_id=h.run_id AND l.guid=h.guid AND l.feature='steer' AND l.type='leg' AND l.t BETWEEN o.t AND h.t) legs, (SELECT round(sum(json_extract(l.payload,'\$.path_len')),1) FROM event l WHERE l.run_id=h.run_id AND l.guid=h.guid AND l.feature='steer' AND l.type='leg' AND l.t BETWEEN o.t AND h.t) path_len FROM event h JOIN event o ON o.run_id=h.run_id AND o.guid=h.guid AND o.type='hop_open' AND json_extract(o.payload,'\$.trip_no')=json_extract(h.payload,'\$.trip_no') AND json_extract(o.payload,'\$.hop')=json_extract(h.payload,'\$.hop') AND o.t<=h.t WHERE h.run_id>=$R AND h.type='hop_done' AND h.guid IN (7,160) AND o.t=(SELECT max(o2.t) FROM event o2 WHERE o2.run_id=h.run_id AND o2.guid=h.guid AND o2.type='hop_open' AND o2.t<=h.t)"
q "5a. legs per caller" "SELECT json_extract(payload,'\$.caller') caller, count(*) legs, sum(json_extract(payload,'\$.far')) far_legs FROM event WHERE $LEG GROUP BY 1 ORDER BY 2 DESC"
q "5b. blocked" "SELECT run_id, guid, map, round(x,1) x, round(y,1) y, round(z,1) z, json_extract(payload,'\$.caller') caller, json_extract(payload,'\$.dst_shortcut') dst_shortcut, json_extract(payload,'\$.tries') tries FROM event WHERE run_id>=$R AND feature='steer' AND type='blocked'"
q "falls" "SELECT run_id, guid, round(z,1) z, round(json_extract(payload,'\$.ground_z'),1) ground_z, round(json_extract(payload,'\$.drop'),1) drop_yd FROM event WHERE run_id>=$R AND feature='steer' AND type='fall'"
