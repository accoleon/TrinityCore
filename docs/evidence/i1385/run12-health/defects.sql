-- Run 12 per-spec cause reads over a boot's bots-events.sqlite (sqlite3 -readonly <db> < defects.sql):
-- cast refusals and verified casts per player and spell inside the pulls, for the top-gap specs' players.
.headers on
.mode list
.separator ' | '
CREATE TEMP VIEW pulls AS SELECT id, encounter_id, opened_ms, ended_ms FROM encounter;
CREATE TEMP VIEW who AS SELECT DISTINCT guid, name AS player FROM encounter_player WHERE name IN ('Kozal','Wghunt','Kevyn','Yves','Joel','Gregory','Wgmage','Sarsam','Wgdruid','Hrdruid');
SELECT '== cast refusals inside pulls, per player, spell, result (top 40)' AS section;
SELECT w.player, json_extract(e.payload,'$.spell') AS spell, json_extract(e.payload,'$.result') AS result, COUNT(*) AS n, COUNT(DISTINCT p.id) AS pulls
  FROM event e JOIN who w ON w.guid = e.guid JOIN pulls p ON e.t BETWEEN p.opened_ms AND p.ended_ms
 WHERE e.type = 'cast_refused' GROUP BY 1,2,3 ORDER BY n DESC LIMIT 40;
SELECT '== verified casts inside pulls, per player and spell' AS section;
SELECT w.player, json_extract(e.payload,'$.spell') AS spell, COUNT(*) AS n
  FROM event e JOIN who w ON w.guid = e.guid JOIN pulls p ON e.t BETWEEN p.opened_ms AND p.ended_ms
 WHERE e.type = 'cast_verified' GROUP BY 1,2 ORDER BY 1, n DESC;
