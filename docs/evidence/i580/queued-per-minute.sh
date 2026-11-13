#!/usr/bin/env bash
# queued-per-minute.sh <sqlite> <run_id>: finder.queue result=queued rows per dungeon per minute (PST), plus totals of every result.
db=$1; run=$2
sqlite3 -readonly -header -column "$db" "
SELECT strftime('%H:%M', t/1000 - 8*3600, 'unixepoch') AS min_pst,
  SUM(json_extract(payload,'\$.lfg_dungeon')=2362) AS q2362, SUM(json_extract(payload,'\$.lfg_dungeon')=2361) AS q2361,
  SUM(json_extract(payload,'\$.lfg_dungeon')=1193) AS q1193, SUM(json_extract(payload,'\$.lfg_dungeon')=1206) AS q1206
FROM event WHERE run_id=$run AND subsystem='Group' AND feature='finder' AND type='queue' AND json_extract(payload,'\$.result')='queued'
GROUP BY 1 ORDER BY 1;
SELECT json_extract(payload,'\$.lfg_dungeon') AS dungeon, json_extract(payload,'\$.result') AS result, COUNT(*) AS n
FROM event WHERE run_id=$run AND subsystem='Group' AND feature='finder' AND type='queue' GROUP BY 1,2 ORDER BY 1,2;
SELECT json_extract(payload,'\$.dungeon') AS dungeon, json_extract(payload,'\$.verdict') AS verdict, json_extract(payload,'\$.reason') AS reason, COUNT(*) AS n
FROM event WHERE run_id=$run AND subsystem='Group' AND feature='finder' AND type='candidate' AND json_extract(payload,'\$.verdict')='surplus' GROUP BY 1,2,3 ORDER BY 1,2,3;"
