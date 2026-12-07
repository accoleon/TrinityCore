-- Item 1566 acceptance over bots-events.sqlite (read-only): sqlite3 -readonly <file> < acceptance.sql
.headers on
.mode column
-- the kill (1)
CREATE TEMP VIEW k AS SELECT * FROM encounter WHERE encounter_id = 3470 AND result = 'kill' ORDER BY id DESC LIMIT 1;
SELECT id, run_id, map, instance_id, difficulty, encounter_id, name, lfg_dungeon, group_size, result,
       (ended_ms - opened_ms) / 1000.0 AS seconds FROM k;
SELECT COUNT(*) AS players, SUM(spec > 0) AS with_spec, SUM(role <> '') AS with_role, SUM(item_level > 0) AS with_ilvl,
       SUM(is_bot) AS bots, SUM(deaths) AS deaths FROM encounter_player WHERE encounter = (SELECT id FROM k);
-- Nek'zali's target row (2)
SELECT target_guid, entry, name, max_health, health_start, health_end, damage_all, damage_players, healed, killed,
       damage_all - (health_start - health_end) AS residual_all, damage_all - damage_players AS non_player
  FROM encounter_target WHERE encounter = (SELECT id FROM k) ORDER BY damage_all DESC;
-- damage rows vs target damage_players (3)
SELECT (SELECT SUM(amount) FROM encounter_spell WHERE encounter = (SELECT id FROM k) AND kind = 'damage') AS spell_damage,
       (SELECT SUM(damage_players) FROM encounter_target WHERE encounter = (SELECT id FROM k)) AS target_damage_players;
-- per-player DPS ranking, active time
SELECT p.name, p.class, p.spec, p.role, p.is_bot, p.strategy, p.item_level,
       COALESCE(SUM(CASE WHEN s.kind = 'damage' THEN s.amount END), 0) AS damage,
       ROUND(COALESCE(SUM(CASE WHEN s.kind = 'damage' THEN s.amount END), 0) * 1000.0 / (e.ended_ms - e.opened_ms)) AS dps,
       COALESCE(SUM(CASE WHEN s.kind = 'heal' THEN s.amount END), 0) AS healing,
       COALESCE(SUM(CASE WHEN s.kind = 'absorb' THEN s.amount END), 0) AS absorbs,
       COALESCE(SUM(CASE WHEN s.kind = 'taken' THEN s.amount END), 0) AS taken,
       COALESCE(SUM(CASE WHEN s.kind = 'cast' THEN s.hits END), 0) AS casts,
       p.active_ms, p.present_ms, ROUND(100.0 * p.active_ms / (e.ended_ms - e.opened_ms), 1) AS active_pct, p.deaths
  FROM encounter_player p JOIN k e ON e.id = p.encounter
  LEFT JOIN encounter_spell s ON s.encounter = p.encounter AND s.guid = p.guid
 GROUP BY p.guid ORDER BY dps DESC;
-- absorb rows by player and spell
SELECT p.name, p.role, s.source_entry, s.spell, s.amount, s.hits FROM encounter_spell s JOIN encounter_player p
    ON p.encounter = s.encounter AND p.guid = s.guid WHERE s.encounter = (SELECT id FROM k) AND s.kind = 'absorb' ORDER BY s.amount DESC;
SELECT * FROM encounter_death WHERE encounter = (SELECT id FROM k);
