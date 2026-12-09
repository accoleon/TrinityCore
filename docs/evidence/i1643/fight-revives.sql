-- Per encounter of The Venomous Abyss (map 3004): deaths, entrance revives and EncounterInProgress holds
-- written between the encounter's open and end, and the battle resurrections; read against a slice's
-- logs/worldserver/bots-events.sqlite.
SELECT e.id, e.name, e.result, e.lfg_dungeon, round((e.ended_ms - e.opened_ms) / 1000.0, 1) AS fight_s,
  (SELECT count(*) FROM encounter_death d WHERE d.encounter = e.id) AS deaths,
  (SELECT count(*) FROM event v WHERE v.subsystem = 'Combat' AND v.feature = 'death' AND v.type = 'revived'
     AND json_extract(v.payload, '$.how') = 'dungeon_entrance' AND v.map = e.map AND v.t > e.opened_ms AND v.t < e.ended_ms) AS entrance_revives_in_fight,
  (SELECT count(*) FROM event v WHERE v.subsystem = 'Combat' AND v.feature = 'death' AND v.type = 'revived'
     AND json_extract(v.payload, '$.how') <> 'dungeon_entrance' AND v.map = e.map AND v.t > e.opened_ms AND v.t < e.ended_ms) AS other_revives_in_fight,
  (SELECT count(*) FROM event v WHERE v.subsystem = 'Combat' AND v.feature = 'death' AND v.type = 'held'
     AND json_extract(v.payload, '$.rule') = 'EncounterInProgress' AND v.map = e.map AND v.t >= e.opened_ms AND v.t <= e.ended_ms) AS held_encounter_rows
FROM encounter e WHERE e.map = 3004 ORDER BY e.id;
