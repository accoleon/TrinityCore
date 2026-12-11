#!/bin/sh
# usage: oor_refusals.sh <bots-events.sqlite> <encounter id>
# Out-of-range cast_refused rows per class-5 (priest) bot and per ranged/healer bot in the encounter window, by target.
DB=$1; E=$2
sqlite3 -readonly "$DB" "
SELECT b.name, json_extract(e.payload,'$.target') AS target, count(*)
FROM event e JOIN encounter n ON n.id=$E JOIN bot b ON b.guid=e.guid
WHERE e.t BETWEEN n.opened_ms AND n.ended_ms AND e.type='cast_refused'
  AND json_extract(e.payload,'$.result')='SPELL_FAILED_OUT_OF_RANGE' AND b.class=5
GROUP BY 1,2 ORDER BY 3 DESC;
SELECT 'priest total', count(*) FROM event e JOIN encounter n ON n.id=$E JOIN bot b ON b.guid=e.guid
WHERE e.t BETWEEN n.opened_ms AND n.ended_ms AND e.type='cast_refused'
  AND json_extract(e.payload,'$.result')='SPELL_FAILED_OUT_OF_RANGE' AND b.class=5
  AND json_extract(e.payload,'$.target_friendly')=0;
SELECT 'all bots, enemy targets, by class', b.class, count(*) FROM event e JOIN encounter n ON n.id=$E JOIN bot b ON b.guid=e.guid
WHERE e.t BETWEEN n.opened_ms AND n.ended_ms AND e.type='cast_refused'
  AND json_extract(e.payload,'$.result')='SPELL_FAILED_OUT_OF_RANGE' AND json_extract(e.payload,'$.target_friendly')=0
GROUP BY b.class ORDER BY b.class;"
