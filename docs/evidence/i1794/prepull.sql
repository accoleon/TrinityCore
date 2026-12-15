-- Per staged raid: the finder entry (the stage group line's Group.finder.instant 'joined' row of its leader), the
-- pull it opened (encounter_player), the seconds between, damage its bots did before the pull by target entry, and
-- the pull's targets. Run: sqlite3 -readonly <slice>/logs/worldserver/bots-events.sqlite < prepull.sql
.mode column
.headers on
CREATE TEMP VIEW raid AS
SELECT e.guid AS leader, b.name AS leader_name, e.t AS joined_ms
FROM event e JOIN bot b ON b.guid = e.guid
WHERE e.subsystem = 'Group' AND e.feature = 'finder' AND json_extract(e.payload, '$.result') = 'joined';
CREATE TEMP VIEW raid_pull AS
SELECT r.leader, r.leader_name, r.joined_ms, enc.id AS encounter, enc.opened_ms, enc.ended_ms, enc.result
FROM raid r JOIN encounter_player p ON p.guid = r.leader JOIN encounter enc ON enc.id = p.encounter
WHERE enc.opened_ms > r.joined_ms
  AND NOT EXISTS (SELECT 1 FROM raid r2 WHERE r2.leader = r.leader AND r2.joined_ms > r.joined_ms AND r2.joined_ms < enc.opened_ms);
SELECT leader_name, encounter, result, (opened_ms - joined_ms) / 1000.0 AS stage_to_pull_s, (ended_ms - opened_ms) / 1000.0 AS fight_s
FROM raid_pull ORDER BY encounter;
SELECT rp.leader_name, rp.encounter, json_extract(ev.payload, '$.target_entry') AS entry, json_extract(ev.payload, '$.target') AS target,
       count(*) AS hits, sum(json_extract(ev.payload, '$.amount')) AS damage
FROM raid_pull rp
JOIN encounter_player p ON p.encounter = rp.encounter
JOIN event ev ON ev.guid = p.guid AND ev.subsystem = 'Combat' AND ev.feature = 'damage' AND ev.type = 'done'
 AND ev.t >= rp.joined_ms AND ev.t < rp.opened_ms
GROUP BY 1, 2, 3 ORDER BY 2, 6 DESC;
SELECT rp.leader_name, t.encounter, t.entry, t.name, count(*) AS units, sum(t.damage_players) AS damage_players, sum(t.killed) AS killed
FROM raid_pull rp JOIN encounter_target t ON t.encounter = rp.encounter
GROUP BY 1, 2, 3 ORDER BY 2, 3;
