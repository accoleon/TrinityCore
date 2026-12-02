-- Item 1349: sqlite3 <slice logs>/bots-events.sqlite < events.sql
.print '== 1. interference_close / interference_release, every bot'
SELECT e.t, b.name, json_extract(e.payload,'$.what'), json_extract(e.payload,'$.target'), json_extract(e.payload,'$.aura_id'),
 round(json_extract(e.payload,'$.distance'),1), json_extract(e.payload,'$.reason') FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.feature='spacing' AND json_extract(e.payload,'$.what') IN ('interference_close','interference_release') ORDER BY e.t;
.print '== 1/2. cast_refused result_id=158 per healer, enemy target vs friendly target'
SELECT b.name, CASE WHEN json_extract(e.payload,'$.target_friendly') THEN 'friendly' ELSE 'enemy' END AS side,
 json_extract(e.payload,'$.target'), json_extract(e.payload,'$.spell'), count(*) FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.type='cast_refused' AND json_extract(e.payload,'$.result_id')=158 AND b.name LIKE 'K_heal' GROUP BY 1,2,3,4 ORDER BY 1,2;
.print '== 2. cast_refused result_id=158 per bot (all)'
SELECT b.name, count(*) FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.type='cast_refused' AND json_extract(e.payload,'$.result_id')=158 GROUP BY 1 ORDER BY 1;
.print '== 2. gate=interference not_cast lines'
SELECT e.t, b.name, json_extract(e.payload,'$.spell'), json_extract(e.payload,'$.target'), json_extract(e.payload,'$.line') FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.feature='rotation' AND json_extract(e.payload,'$.gate')='interference' ORDER BY e.t;
.print '== 2. Combat.heal.nothing reasons per healer'
SELECT b.name, json_extract(e.payload,'$.reason'), count(*) FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.feature='heal' AND e.type='nothing' AND b.name LIKE 'K_heal' GROUP BY 1,2 ORDER BY 1;
.print '== 3. Combat.heal.done per healer and target'
SELECT b.name, json_extract(e.payload,'$.target'), count(*) FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.feature='heal' AND e.type='done' AND b.name LIKE 'K_heal' GROUP BY 1,2 ORDER BY 1,2;
.print '== 4. healer posture lines (what, target, count, distance range)'
SELECT b.name, json_extract(e.payload,'$.what'), json_extract(e.payload,'$.target'), count(*), round(min(json_extract(e.payload,'$.distance')),1), round(max(json_extract(e.payload,'$.distance')),1)
 FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name LIKE 'K_heal' AND e.feature='spacing' GROUP BY 1,2,3 ORDER BY 1,2;
