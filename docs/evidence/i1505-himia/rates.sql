-- Run against stacks/active/i1505/logs/worldserver/bots-events.sqlite (sqlite3 -readonly). Bot guid 91 (Himiatest, Holy, level 29).
-- Attempt 1: events 12613 (target attack, 21:32:48 UTC) .. 13931 (died, 21:35:14 UTC). Attempt 2: 13945 .. 14477 (health-floor retreat).
-- Projection retreats held by a wave summon on the bot:
SELECT id, time(t/1000,'unixepoch'), type, json_extract(payload,'$.event_summons'), json_extract(payload,'$.hp')
  FROM event WHERE guid=91 AND feature='retreat' AND type IN ('start','event_held') AND id > 12400 ORDER BY id;
-- Damage done / taken / effective healing in attempt 1:
SELECT 'done', SUM(json_extract(payload,'$.amount')) FROM event WHERE guid=91 AND id BETWEEN 12613 AND 13931 AND feature='damage' AND type='done'
UNION ALL SELECT 'taken', SUM(json_extract(payload,'$.damage')) FROM event WHERE guid=91 AND id BETWEEN 12613 AND 13931 AND feature='damage' AND type='taken'
UNION ALL SELECT 'heal_effective', SUM(json_extract(payload,'$.effective')) FROM event WHERE guid=91 AND id BETWEEN 12613 AND 13931 AND feature='heal' AND type='done';
-- Rotation casts by spell in attempt 1 (heals 20473 19750 85673 82326 633 vs Judgment 275773, Consecration 26573):
SELECT json_extract(payload,'$.spell'), COUNT(*) FROM event WHERE guid=91 AND id BETWEEN 12613 AND 13931 AND feature='rotation' AND type LIKE 'cast_%' GROUP BY 1 ORDER BY 2 DESC;

-- Retribution re-test (spec 70, `.bots gear Himiatest provision dps`, staged 21:54:10 UTC). Wave-1 windows: gossip -> third
-- Primal Fire Elemental kill: 17684-17816, 17895-18013, 18278-18412, 18770-18866. Wave-2 windows: third kill -> death:
-- 17816-17860, 18013-18038, 18412-18443, 18866-18954.
SELECT (SELECT (MAX(t)-MIN(t))/1000.0 FROM event WHERE id IN (17684,17816)) AS s,
       (SELECT SUM(json_extract(payload,'$.amount')) FROM event WHERE guid=91 AND id BETWEEN 17684 AND 17816 AND feature='damage' AND type='done' AND json_extract(payload,'$.target_entry')=191110) AS done_wave1,
       (SELECT SUM(json_extract(payload,'$.damage')) FROM event WHERE guid=91 AND id BETWEEN 17684 AND 17816 AND feature='damage' AND type='taken') AS taken;
-- Retribution rotation casts since the re-test (no Word of Glory 85673 / Lay on Hands 633 cast by the rotation):
SELECT json_extract(payload,'$.spell'), COUNT(*) FROM event WHERE guid=91 AND id > 17500 AND feature='rotation' AND type LIKE 'cast_%' GROUP BY 1 ORDER BY 2 DESC;

-- Retribution with the self-heal rows (2026_12_06_01_characters_bot_rotation_retribution_self_heals.sql), staged 22:05:23 UTC.
-- Wave windows: wave 1 20741 (gossip) - 20887 (third Primal Fire Elemental), wave 2 20887 - 21264 (Water Fury), wave 3 21264 - 21470
-- (objective 430311 credited); turn-in 22426 (22:10:00).
SELECT id, time(t/1000,'unixepoch'), feature, type FROM event WHERE guid=91 AND id IN (20741, 20887, 21264, 21470, 21471, 22426);
SELECT json_extract(payload,'$.spell'), COUNT(*) FROM event WHERE guid=91 AND id BETWEEN 20741 AND 21470 AND feature='rotation' AND type LIKE 'cast_%' AND json_extract(payload,'$.spell') IN (85673, 633) GROUP BY 1;
SELECT COUNT(*) FROM event WHERE guid=91 AND id BETWEEN 20741 AND 21470 AND feature IN ('retreat','death') AND type IN ('start','died');
