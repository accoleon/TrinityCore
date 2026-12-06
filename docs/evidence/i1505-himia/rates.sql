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
