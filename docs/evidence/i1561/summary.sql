-- Per bot on step 336 (Cracktooth 187528, quest 66265): retreats with their attacker counts, how each ended,
-- deaths, and whether the kill credited. Run: sqlite3 -readonly <slice>/logs/worldserver/bots-events.sqlite < summary.sql
.mode column
.headers on
SELECT b.name,
  (SELECT group_concat(json_extract(e.payload,'$.attackers'), ',') FROM event e WHERE e.guid=b.guid AND e.feature='retreat' AND e.type='start') AS attackers_per_retreat_start,
  (SELECT group_concat(json_extract(e.payload,'$.ended_by')||':'||json_extract(e.payload,'$.attackers'), ',') FROM event e WHERE e.guid=b.guid AND e.feature='retreat' AND e.type='end') AS retreat_end_by_attackers,
  (SELECT count(*) FROM event e WHERE e.guid=b.guid AND e.feature='death' AND e.type='died') AS deaths,
  (SELECT group_concat(json_extract(e.payload,'$.killer_name')||'@('||round(e.x)||','||round(e.y)||')', '; ') FROM event e WHERE e.guid=b.guid AND e.feature='death' AND e.type='died') AS deaths_at,
  (SELECT count(*) FROM event e WHERE e.guid=b.guid AND e.type='objective' AND json_extract(e.payload,'$.quest')=66265) AS cracktooth_credit,
  (SELECT count(*) FROM event e WHERE e.guid=b.guid AND e.payload LIKE '%step_kills_bot%') AS step_kills_bot
FROM bot b WHERE b.name IN ('Retbase','Retbaseb','Retfix','Retfixb','Retfixc') ORDER BY b.name;
