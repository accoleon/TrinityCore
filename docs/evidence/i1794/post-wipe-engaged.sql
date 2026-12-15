-- The creatures a raid engaged (Group.pull.engaged) after its last wipe pull, by entry, with the first engage in seconds
-- after the wipe. Run with the leader edited like wipe-walk.sql.
.mode column
.headers on
CREATE TEMP TABLE leader (name TEXT); INSERT INTO leader VALUES ('Rilagloutd');
CREATE TEMP VIEW wipe AS SELECT e.id, e.ended_ms FROM encounter e JOIN encounter_player p ON p.encounter = e.id JOIN bot b ON b.guid = p.guid
  WHERE b.name = (SELECT name FROM leader) AND e.result = 'wipe' ORDER BY e.id DESC LIMIT 1;
SELECT json_extract(ev.payload, '$.entry') AS entry, json_extract(ev.payload, '$.name') AS name, count(*) AS engages,
  round((min(ev.t) - (SELECT ended_ms FROM wipe)) / 1000.0, 1) AS first_s
FROM event ev JOIN encounter_player p ON p.guid = ev.guid AND p.encounter = (SELECT id FROM wipe)
WHERE ev.subsystem = 'Group' AND ev.feature = 'pull' AND ev.type = 'engaged' AND ev.t > (SELECT ended_ms FROM wipe)
GROUP BY 1 ORDER BY 4;
