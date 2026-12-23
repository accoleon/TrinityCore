-- sqlite3 -readonly <bots-events.sqlite> < chromie-report.sql
-- Window: staging (2026-12-22 20:36:59 PST) to staging + 360 s.
.headers on
.mode column
CREATE TEMP TABLE w AS SELECT CAST(strftime('%s','2026-12-23 04:36:59') AS INTEGER)*1000 AS t0, CAST(strftime('%s','2026-12-23 04:42:59') AS INTEGER)*1000 AS t1;
CREATE TEMP TABLE e AS SELECT event.*, subsystem||'.'||feature||'.'||type AS k FROM event, w WHERE t >= t0 AND t < t1;
CREATE TEMP TABLE zy AS SELECT guid, t AS open_t FROM e WHERE k='Guide.step.open' AND json_extract(payload,'$.step')=1 AND json_extract(payload,'$.guide') LIKE '%The Waking Shores (Full Zone)' GROUP BY guid;
CREATE TEMP TABLE rx AS SELECT guid, t AS open_t FROM e WHERE k='Guide.step.open' AND json_extract(payload,'$.step')=1 AND json_extract(payload,'$.guide') LIKE 'RestedXP%DF Alliance Intro%' GROUP BY guid;

.print '== 1. trips to map 0 within 6 yd of (-8309, 336) with to_z < 120 (expected 0)'
SELECT count(*) AS n FROM trip, w WHERE opened_ms >= t0 AND opened_ms < t1 AND to_map=0 AND (to_x+8309)*(to_x+8309)+(to_y-336)*(to_y-336) <= 36 AND to_z < 120;

.print '== 2. Zygor-guide bots'
SELECT b.name,
 (SELECT count(*) FROM e WHERE e.guid=zy.guid AND k='Guide.step.use_in_place') AS in_place,
 (SELECT printf('%.0f,%.0f,%.1f', x,y,z) FROM e WHERE e.guid=zy.guid AND k='Guide.interact.use' AND json_extract(payload,'$.item')=205456 LIMIT 1) AS used_at,
 (SELECT count(*) FROM e WHERE e.guid=zy.guid AND k='Guide.interact.use' AND json_extract(payload,'$.item')=205456) AS uses,
 (SELECT count(*) FROM e WHERE e.guid=zy.guid AND k='Guide.quest.objective' AND json_extract(payload,'$.objective')=451774) AS credit,
 (SELECT printf('%.0f,%.0f,%.1f', x,y,z) FROM e WHERE e.guid=zy.guid AND t > (SELECT min(t)+1000 FROM e u WHERE u.guid=zy.guid AND u.k='Guide.interact.use' AND json_extract(u.payload,'$.item')=205456) AND x IS NOT NULL ORDER BY t,id LIMIT 1) AS after_pos,
 (SELECT count(*) FROM e WHERE e.guid=zy.guid AND k='Guide.interact.talk' AND json_extract(payload,'$.entry')=189569 AND json_extract(payload,'$.quest')=65436) AS wrathion,
 (SELECT count(*) FROM e WHERE e.guid=zy.guid AND k='Guide.quest.turned_in' AND json_extract(payload,'$.quest')=65436) AS turned_in,
 printf('%.1f', ((SELECT min(t) FROM e WHERE e.guid=zy.guid AND k='Guide.step.done' AND json_extract(payload,'$.step')=1)-open_t)/1000.0) AS step1_s
FROM zy JOIN bot b USING(guid) ORDER BY b.name;

.print '== 2 counts'
SELECT count(*) AS zygor_bots,
 sum(EXISTS(SELECT 1 FROM e WHERE e.guid=zy.guid AND k='Guide.step.use_in_place')) AS in_place,
 sum(EXISTS(SELECT 1 FROM e WHERE e.guid=zy.guid AND k='Guide.interact.use' AND json_extract(payload,'$.item')=205456)) AS used,
 sum(EXISTS(SELECT 1 FROM e WHERE e.guid=zy.guid AND k='Guide.quest.objective' AND json_extract(payload,'$.objective')=451774)) AS credited,
 sum(EXISTS(SELECT 1 FROM e WHERE e.guid=zy.guid AND k='Guide.interact.talk' AND json_extract(payload,'$.entry')=189569)) AS wrathion,
 sum(EXISTS(SELECT 1 FROM e WHERE e.guid=zy.guid AND k='Guide.quest.turned_in' AND json_extract(payload,'$.quest')=65436)) AS turned_in
FROM zy;

.print '== 3. island_recovery / hop_failed / bot_stopped (all bots, window)'
SELECT 'trip' AS src, outcome AS what, count(*) AS n FROM trip, w WHERE opened_ms >= t0 AND opened_ms < t1 GROUP BY outcome;
SELECT k, map, count(*) AS n FROM e WHERE k LIKE '%island_recovery%' OR k LIKE '%hop_failed%' OR k LIKE '%bot_stopped%' OR k='Guide.step.failed' GROUP BY k, map;
SELECT b.name, k, map, printf('%.0f,%.0f,%.0f',x,y,z) AS pos, substr(payload,1,200) AS payload FROM e JOIN bot b USING(guid) WHERE k LIKE '%island_recovery%' OR k LIKE '%hop_failed%' OR k LIKE '%bot_stopped%' OR k='Guide.step.failed';

.print '== 4. RestedXP-guide bots: trips to (-8308.8, 336.3, 155.4)'
SELECT count(DISTINCT rx.guid) AS restedxp_bots,
 count(DISTINCT CASE WHEN t.id IS NOT NULL THEN rx.guid END) AS opened,
 count(DISTINCT CASE WHEN t.outcome='arrived' THEN rx.guid END) AS arrived
FROM rx LEFT JOIN trip t ON t.guid=rx.guid AND t.to_map=0 AND abs(t.to_x+8308.8)<1 AND abs(t.to_y-336.3)<1 AND abs(t.to_z-155.4)<1;
SELECT b.name, t.outcome, count(*) AS n, printf('%.1f', avg(t.ended_ms-t.opened_ms)/1000.0) AS s FROM rx JOIN bot b USING(guid) JOIN trip t ON t.guid=rx.guid AND t.to_map=0 AND abs(t.to_x+8308.8)<1 AND abs(t.to_y-336.3)<1 GROUP BY b.name, t.outcome;
