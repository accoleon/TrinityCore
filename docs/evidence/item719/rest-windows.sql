-- Item 719: every rest window of one bot in the slice's event store (sqlite3 -readonly bots-events.sqlite < this),
-- with the core's environmental ticks inside [rest.start, the next rest.end after it] and the guard's moved/refused rows.
-- env_type 1 = drowning, 3 = lava. Set the bot's guid counter in the first CTE.
WITH bot AS (SELECT 9 AS guid),   -- Halsey (Player-1-00000009)
s AS (SELECT id, guid, run_id, t, json_extract(payload, '$.rest_id') AS rid FROM event
      WHERE subsystem = 'Combat' AND feature = 'rest' AND type = 'start' AND guid IN (SELECT guid FROM bot)),
e1 AS (SELECT s.*, (SELECT min(e.id) FROM event e WHERE e.guid = s.guid AND e.run_id = s.run_id AND e.subsystem = 'Combat'
                   AND e.feature = 'rest' AND e.type = 'end' AND e.id > s.id) AS end_id FROM s),
w AS (SELECT e1.*, (SELECT e.t FROM event e WHERE e.id = e1.end_id) AS t_end FROM e1)
SELECT w.run_id, w.id AS start_id, w.rid AS rest_id, w.t_end - w.t AS ms,
  (SELECT json_extract(e.payload, '$.reason') FROM event e WHERE e.id = w.end_id) AS end_reason,
  (SELECT count(*) FROM event e WHERE e.guid = w.guid AND e.run_id = w.run_id AND e.feature = 'death' AND e.type = 'environmental'
     AND json_extract(e.payload, '$.env_type') = 3 AND e.t BETWEEN w.t AND w.t_end) AS lava,
  (SELECT count(*) FROM event e WHERE e.guid = w.guid AND e.run_id = w.run_id AND e.feature = 'death' AND e.type = 'environmental'
     AND json_extract(e.payload, '$.env_type') = 1 AND e.t BETWEEN w.t AND w.t_end) AS drown,
  (SELECT min(e.t) - w.t FROM event e WHERE e.guid = w.guid AND e.run_id = w.run_id AND e.feature = 'death' AND e.type = 'environmental'
     AND e.t BETWEEN w.t AND w.t_end) AS first_tick_ms,
  (SELECT count(*) FROM event e WHERE e.guid = w.guid AND e.run_id = w.run_id AND e.feature = 'rest' AND e.type = 'moved'
     AND e.t BETWEEN w.t AND w.t_end) AS moved,
  (SELECT count(*) FROM event e WHERE e.guid = w.guid AND e.run_id = w.run_id AND e.feature = 'rest' AND e.type = 'refused'
     AND e.t BETWEEN w.t AND w.t_end) AS refused
FROM w ORDER BY w.id;
