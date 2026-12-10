-- Event-db assertions for item 1746 (slice i1746e, one boot): run with
--   sqlite3 -header -column logs/worldserver/bots-events.sqlite < docs/evidence/i1746d/events.sql
-- Roster A = names ending in 'sja' (instance 1), roster B = the reference roster staged with --suffix b.

-- 1. Roster A's wing kills (instance 1).
SELECT id, instance_id, encounter_id, name, lfg_dungeon, result, opened_ms, ended_ms
FROM encounter WHERE instance_id = 1 ORDER BY id;

-- 2. Roster A's run end: how it ended and how long after the second kill.
SELECT json_extract(e.payload, '$.ended_by') AS ended_by,
       json_extract(e.payload, '$.done') AS done, json_extract(e.payload, '$.total') AS total,
       (e.t - (SELECT max(ended_ms) FROM encounter WHERE instance_id = 1 AND result = 'kill')) / 1000.0 AS s_after_second_kill,
       json_extract(e.payload, '$.why') AS why
FROM event e WHERE e.feature = 'run' AND e.type = 'end' AND json_extract(e.payload, '$.instance_id') = 1;

-- 3. The ending decision row (lead.drive result=ending) of instance 1.
SELECT (e.t - (SELECT max(ended_ms) FROM encounter WHERE instance_id = 1 AND result = 'kill')) / 1000.0 AS s_after_second_kill,
       json_extract(e.payload, '$.ended_by') AS ended_by
FROM event e WHERE e.feature = 'lead' AND e.type = 'drive' AND json_extract(e.payload, '$.result') = 'ending'
  AND json_extract(e.payload, '$.instance_id') = 1;

-- 4. Whether any finder_complete fallback drove instance 1.
SELECT count(*) AS finder_complete_rows FROM event
WHERE json_extract(payload, '$.instance_id') = 1 AND payload LIKE '%finder_complete%';

-- 5. Roster A's seats: left_group rows (one per bot).
SELECT count(*) AS left_group_rows, count(DISTINCT e.guid) AS left_group_bots
FROM event e JOIN bot b ON b.guid = e.guid
WHERE e.feature = 'run' AND e.type = 'leave' AND json_extract(e.payload, '$.result') = 'left_group' AND b.name LIKE '%sja';

-- 6. Roster B: finder queue rows, run.enter into wing 3316, and party_full refusals over the whole boot.
SELECT (SELECT count(DISTINCT e.guid) FROM event e JOIN bot b ON b.guid = e.guid
          WHERE e.feature = 'finder' AND e.type = 'queue' AND json_extract(e.payload, '$.result') = 'queued' AND b.name LIKE '%b') AS b_queued_bots,
       (SELECT count(DISTINCT e.guid) FROM event e JOIN bot b ON b.guid = e.guid
          WHERE e.feature = 'run' AND e.type = 'enter' AND json_extract(e.payload, '$.lfg_dungeon') = 3316 AND b.name LIKE '%b') AS b_entered_bots,
       (SELECT group_concat(DISTINCT json_extract(e.payload, '$.instance_id')) FROM event e JOIN bot b ON b.guid = e.guid
          WHERE e.feature = 'run' AND e.type = 'enter' AND b.name LIKE '%b') AS b_instance_ids,
       (SELECT count(*) FROM event WHERE payload LIKE '%party_full%') AS party_full_rows;
