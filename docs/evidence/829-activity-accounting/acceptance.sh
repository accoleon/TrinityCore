#!/usr/bin/env bash
# Item 829 acceptance: the brief's checks 1-5 and the vplan's checks, against a stack's bots-events.sqlite.
# Usage: acceptance.sh <bots-events.sqlite> [bot B name]
set -u
DB="$1"; B="${2:-Galthis}"
q() { echo "\$ sqlite3 -readonly -header \"$DB\" \"$1\""; sqlite3 -readonly -header "$DB" "$1"; echo; }
SUM='(dead_ms+transit_ms+combat_ms+retreat_ms+rest_ms+cast_ms+walking_ms+moving_other_ms+standing_ms+unclassified_ms)'
RUN='(SELECT MAX(run_id) FROM run)'
echo "== 1. class-ms sum = ended_ms - opened_ms on every closed row of the current run (closed, mismatches) =="
for t in attempt trip segment; do
  q "SELECT '$t' AS tbl, COUNT(*) AS closed, SUM($SUM <> ended_ms - opened_ms) AS mismatches, SUM(dead_ms IS NULL) AS null_totals FROM $t WHERE run_id=$RUN AND ended_ms IS NOT NULL"
done
HSUM='(h.dead_ms+h.transit_ms+h.combat_ms+h.retreat_ms+h.rest_ms+h.cast_ms+h.walking_ms+h.moving_other_ms+h.standing_ms+h.unclassified_ms)'
q "SELECT 'hop' AS tbl, COUNT(*) AS closed, SUM($HSUM <> h.ended_ms - h.opened_ms) AS mismatches, SUM(h.dead_ms IS NULL) AS null_totals FROM hop h JOIN trip t ON t.id = h.trip_id WHERE t.run_id=$RUN AND h.ended_ms IS NOT NULL"
echo "== 2. per closed trip: duration, class ms, odometer, max step, repaths; oracle straight(trip_open -> trip_close) <= odometer_yd =="
q "SELECT t.id, b.name, t.outcome, t.ended_ms-t.opened_ms AS dur_ms, t.dead_ms, t.transit_ms, t.combat_ms, t.retreat_ms, t.rest_ms, t.cast_ms, t.walking_ms, t.moving_other_ms, t.standing_ms, t.unclassified_ms, ROUND(t.odometer_yd,1) AS odometer_yd, ROUND(t.max_step_yd,1) AS max_step_yd, t.repaths, ROUND((SELECT SQRT((c.x-o.x)*(c.x-o.x)+(c.y-o.y)*(c.y-o.y)) FROM event o, event c WHERE o.trip_id=t.id AND o.type='trip_open' AND c.trip_id=t.id AND c.type='trip_close' AND o.map=c.map),1) AS straight_yd FROM trip t JOIN bot b USING(guid) WHERE t.run_id=$RUN AND t.ended_ms IS NOT NULL ORDER BY t.id"
q "SELECT COUNT(*) AS trips_with_both_positions, SUM(straight > odo + 0.01) AS oracle_violations FROM (SELECT t.odometer_yd AS odo, (SELECT SQRT((c.x-o.x)*(c.x-o.x)+(c.y-o.y)*(c.y-o.y)) FROM event o, event c WHERE o.trip_id=t.id AND o.type='trip_open' AND c.trip_id=t.id AND c.type='trip_close' AND o.map=c.map) AS straight FROM trip t WHERE t.run_id=$RUN AND t.ended_ms IS NOT NULL) WHERE straight IS NOT NULL"
echo "== 3. bot B combat segments =="
q "SELECT s.id, b.name, s.activity, s.ended_by, s.ended_ms-s.opened_ms AS dur_ms, s.combat_ms, s.target_entry FROM segment s JOIN bot b USING(guid) WHERE b.name='$B' AND s.run_id=$RUN AND s.ended_ms IS NOT NULL AND s.combat_ms > 0 AND (s.activity='combat' OR s.ended_by='combat') ORDER BY s.id LIMIT 10"
q "SELECT b.name, COUNT(*) AS combat_segments, SUM(s.combat_ms) AS combat_ms FROM segment s JOIN bot b USING(guid) WHERE s.run_id=$RUN AND s.activity='combat' AND s.ended_ms IS NOT NULL GROUP BY 1"
echo "== 4. segment volume: closed segments per bot-hour, counts per ended_by =="
q "SELECT b.name, COUNT(*) AS segments, ROUND(SUM(s.ended_ms-s.opened_ms)/3600000.0,3) AS bot_hours, ROUND(COUNT(*)/(SUM(s.ended_ms-s.opened_ms)/3600000.0)) AS per_bot_hour FROM segment s JOIN bot b USING(guid) WHERE s.run_id=$RUN AND s.ended_ms IS NOT NULL GROUP BY 1 ORDER BY 1"
q "SELECT ended_by, COUNT(*) AS n, ROUND(AVG(ended_ms-opened_ms)) AS mean_ms FROM segment WHERE run_id=$RUN AND ended_ms IS NOT NULL GROUP BY 1 ORDER BY n DESC"
q "SELECT activity, COUNT(*) AS n, SUM(ended_ms-opened_ms<1000) AS under_1s FROM segment WHERE run_id=$RUN AND ended_ms IS NOT NULL GROUP BY 1 ORDER BY n DESC"
echo "== vplan 1-3 =="
q "SELECT COUNT(*), SUM($SUM <> ended_ms - opened_ms) FROM trip WHERE run_id=$RUN AND ended_ms IS NOT NULL"
q "SELECT COUNT(*), SUM($SUM <> ended_ms - opened_ms) FROM segment WHERE run_id=$RUN AND ended_ms IS NOT NULL"
q "SELECT ROUND(100.0*SUM(unclassified_ms)/SUM(ended_ms-opened_ms),2) FROM trip WHERE run_id=$RUN AND ended_ms IS NOT NULL"
