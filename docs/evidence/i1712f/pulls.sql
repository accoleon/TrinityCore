-- Per Twin Fangs pull (bots-events.sqlite): the roster (the suffix of a bot name), kill seconds, Vile Flood 1294605 hits and
-- players hit, Sanguine Storm 1306876 hits, deaths (all, and by Vile Flood), Death Grip 49576 peel casts at a twin.
WITH enc AS (SELECT id, opened_ms, ended_ms, result FROM encounter WHERE encounter_id = 3421)
SELECT e.id AS enc,
  (SELECT substr(MIN(name), -1) FROM encounter_player p WHERE p.encounter = e.id AND p.name LIKE 'Gelchanes%' OR (p.encounter = e.id AND p.name LIKE 'Vlamae%')) AS roster,
  e.result, ROUND((e.ended_ms - e.opened_ms) / 1000.0, 1) AS kill_s,
  (SELECT COALESCE(SUM(hits), 0) FROM encounter_spell s WHERE s.encounter = e.id AND s.spell = 1294605 AND s.kind = 'taken') AS vf_hits,
  (SELECT COUNT(DISTINCT guid) FROM encounter_spell s WHERE s.encounter = e.id AND s.spell = 1294605 AND s.kind = 'taken') AS vf_players,
  (SELECT COALESCE(SUM(hits), 0) FROM encounter_spell s WHERE s.encounter = e.id AND s.spell = 1306876 AND s.kind = 'taken') AS storm_hits,
  (SELECT COUNT(*) FROM encounter_death d WHERE d.encounter = e.id) AS deaths,
  (SELECT COUNT(*) FROM encounter_death d WHERE d.encounter = e.id AND d.spell = 1294605) AS vf_deaths,
  (SELECT group_concat(spell || 'x' || n) FROM (SELECT spell, COUNT(*) n FROM encounter_death d WHERE d.encounter = e.id GROUP BY spell)) AS deaths_by_spell,
  (SELECT COUNT(*) FROM event v JOIN encounter_player p ON p.encounter = e.id AND p.guid = v.guid
     WHERE v.t BETWEEN e.opened_ms AND e.ended_ms AND v.feature = 'rotation' AND v.type = 'cast'
       AND json_extract(v.payload, '$.what') = 'peel' AND json_extract(v.payload, '$.spell') = 49576
       AND json_extract(v.payload, '$.target_entry') IN (257361, 257368)) AS grip_twin
FROM encounter e ORDER BY e.id;
