#!/usr/bin/env bash
# Item 1234: walk_reject rows per caller and reason on the follow legs, and the unstick/gave_up rows by spot, of one
# bot event log since a wave start: walk-rejects.sh <bots-events.sqlite> <since-ms>
DB=$1; S=$2
sqlite3 "file:$DB?mode=ro" "
SELECT 'walk_reject', json_extract(payload,'\$.caller'), json_extract(payload,'\$.reason'), json_extract(payload,'\$.candidate'), COUNT(*)
  FROM event WHERE t>=$S AND feature='steer' AND type='walk_reject' AND json_extract(payload,'\$.caller') LIKE 'follow%' GROUP BY 2,3,4;
SELECT 'unstick_at', round(x), round(y), COUNT(*) FROM event WHERE t>=$S AND feature='follow' AND type='unstick' GROUP BY 2,3;
SELECT 'gave_up', json_extract(payload,'\$.instance_id'), json_extract(payload,'\$.hold'), json_extract(payload,'\$.straggler'), round(json_extract(payload,'\$.straggler_yd'),1)
  FROM event WHERE t>=$S AND type='regroup' AND json_extract(payload,'\$.result')='gave_up';"
