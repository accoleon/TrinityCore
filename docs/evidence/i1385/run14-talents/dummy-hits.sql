-- Script spells hit by the four caster bots at the Raider's Training Dummy (entry 31146), per boot (run_id), from the
-- Bot.Debug.SpellHits rows: Prismatic Bolt 1295924/1295939, Arcane Orb 153640, Malefic Grasp 1261153, Drain Soul 198590,
-- Deep Breath 353759, Maneuverability's Melt Armor 441172.
SELECT e.run_id, b.name, json_extract(e.payload,'$.spell') AS spell, json_extract(e.payload,'$.kind') AS kind,
       count(*) AS hits, sum(json_extract(e.payload,'$.amount')) AS amount
FROM event e JOIN bot b ON b.guid = e.guid
WHERE e.type = 'spellhit' AND json_extract(e.payload,'$.victim') = 'Raider''s Training Dummy'
  AND json_extract(e.payload,'$.spell') IN (1295924, 1295939, 153640, 1261153, 198590, 353759, 441172)
GROUP BY 1, 2, 3, 4 ORDER BY 1, 2, 3;
