-- per bot: fights, kills/hour, combat seconds, outcomes
SELECT c.name, COUNT(*) fights, SUM(f.outcome='won') won, SUM(f.outcome='died') died, SUM(f.outcome='retreat_died') retreat_died,
 SUM(f.outcome='retreated') retreated, SUM(f.outcome='evaded') evaded, ROUND(SUM(f.duration_ms)/1000) combat_s,
 ROUND(TIMESTAMPDIFF(SECOND,MIN(f.started_at),NOW())) window_s
FROM bot_fight f JOIN characters c ON c.guid=f.guid GROUP BY c.name;
-- kills per hour (combatant leave=killed) over the observation window
SELECT c.name, SUM(e.c_left='killed') kills,
 ROUND(SUM(e.c_left='killed')*3600/TIMESTAMPDIFF(SECOND,(SELECT MIN(started_at) FROM bot_fight),NOW()),1) kills_per_hour
FROM bot_fight_event e JOIN bot_fight f ON f.id=e.fight_id JOIN characters c ON c.guid=f.guid WHERE e.kind='leave' GROUP BY c.name;
-- recovering: gap between a retreat fight's end and the next fight's start (s), per bot
SELECT c.name, COUNT(*) retreats, ROUND(AVG(TIMESTAMPDIFF(SECOND, DATE_ADD(f.started_at, INTERVAL f.duration_ms/1000 SECOND), n.started_at))) avg_gap_s
FROM bot_fight f JOIN characters c ON c.guid=f.guid
JOIN bot_fight n ON n.guid=f.guid AND n.started_at=(SELECT MIN(x.started_at) FROM bot_fight x WHERE x.guid=f.guid AND x.started_at>f.started_at)
WHERE f.outcome IN ('retreated') GROUP BY c.name;
-- retreats by bot hp band at the retreat event
SELECT c.name, FLOOR(e.hp_pct/20)*20 hp_band, COUNT(*) retreats FROM bot_fight_event e JOIN bot_fight f ON f.id=e.fight_id JOIN characters c ON c.guid=f.guid
WHERE e.kind='retreat' GROUP BY c.name, hp_band ORDER BY c.name, hp_band;
-- peak bucket distribution
SELECT peak_bucket, COUNT(*) FROM bot_fight GROUP BY peak_bucket;
