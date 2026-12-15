-- One raid (its leader named in the `leader` table below; run with that line edited, e.g. sed s/Rilagloul/Rilaglouq/): its
-- last wipe pull, where its members revived after it, the seconds from the wipe to the next pull, damage done between
-- the wipe and the next pull by target entry, and the next pull's targets.
.mode column
.headers on
CREATE TEMP TABLE leader (name TEXT); INSERT INTO leader VALUES ('Rilagloul');
CREATE TEMP VIEW l_bots AS SELECT guid, name FROM bot
  WHERE guid IN (SELECT guid FROM encounter_player WHERE encounter = (SELECT max(e.id) FROM encounter e JOIN encounter_player p ON p.encounter = e.id JOIN bot b ON b.guid = p.guid WHERE b.name = (SELECT name FROM leader) AND e.result = 'wipe'));
CREATE TEMP VIEW wipe AS SELECT e.id, e.ended_ms FROM encounter e JOIN encounter_player p ON p.encounter = e.id JOIN bot b ON b.guid = p.guid
  WHERE b.name = (SELECT name FROM leader) AND e.result = 'wipe' ORDER BY e.id DESC LIMIT 1;
-- The next pull: its encounter row once it closed, else the first Group.pull.engaged row naming a boss of the wipe pull.
CREATE TEMP VIEW repull_row AS SELECT e.id, e.opened_ms, e.ended_ms, e.result FROM encounter e JOIN encounter_player p ON p.encounter = e.id JOIN bot b ON b.guid = p.guid
  WHERE b.name = (SELECT name FROM leader) AND e.opened_ms > (SELECT ended_ms FROM wipe) ORDER BY e.id LIMIT 1;
CREATE TEMP VIEW repull AS
SELECT (SELECT id FROM repull_row) AS id,
  COALESCE((SELECT opened_ms FROM repull_row), (SELECT min(ev.t) FROM event ev JOIN l_bots l ON l.guid = ev.guid
    WHERE ev.subsystem = 'Group' AND ev.feature = 'pull' AND ev.type = 'engaged' AND ev.t > (SELECT ended_ms FROM wipe)
      AND json_extract(ev.payload, '$.entry') IN (SELECT entry FROM encounter_target WHERE encounter = (SELECT id FROM wipe) AND max_health > 0 AND killed = 0 AND entry IN (257361, 257368, 257347)))) AS opened_ms,
  (SELECT ended_ms FROM repull_row) AS ended_ms, COALESCE((SELECT result FROM repull_row), 'open') AS result;
SELECT (SELECT id FROM wipe) AS wipe_encounter, (SELECT id FROM repull) AS next_encounter, (SELECT result FROM repull) AS next_result,
  ((SELECT opened_ms FROM repull) - (SELECT ended_ms FROM wipe)) / 1000.0 AS wipe_to_pull_s, (SELECT count(*) FROM l_bots) AS members;
SELECT ev.type, count(*) AS rows, round((min(ev.t) - (SELECT ended_ms FROM wipe)) / 1000.0, 1) AS first_s, round((max(ev.t) - (SELECT ended_ms FROM wipe)) / 1000.0, 1) AS last_s, round(min(ev.x), 1) AS min_x, round(max(ev.x), 1) AS max_x, round(min(ev.y), 1) AS min_y, round(max(ev.y), 1) AS max_y,
  round(avg(ev.z), 1) AS avg_z
FROM event ev JOIN l_bots l ON l.guid = ev.guid
WHERE ev.subsystem = 'Combat' AND ev.feature = 'death' AND ev.type IN ('died', 'revived') AND ev.t >= (SELECT ended_ms FROM wipe) - 5000
  AND ev.t < (SELECT opened_ms FROM repull)
GROUP BY 1;
SELECT json_extract(ev.payload, '$.target_entry') AS entry, json_extract(ev.payload, '$.target') AS target, count(*) AS hits,
  sum(json_extract(ev.payload, '$.amount')) AS damage
FROM event ev JOIN l_bots l ON l.guid = ev.guid
WHERE ev.subsystem = 'Combat' AND ev.feature = 'damage' AND ev.type = 'done'
  AND ev.t >= (SELECT ended_ms FROM wipe) AND ev.t < (SELECT opened_ms FROM repull)
GROUP BY 1 ORDER BY 4 DESC;
SELECT t.entry, t.name, count(*) AS units FROM encounter_target t WHERE t.encounter = (SELECT id FROM repull) GROUP BY 1;
