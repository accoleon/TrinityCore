-- Item 1347: sqlite3 <slice logs>/bots-events.sqlite < events.sql
-- 2. Combat.rotation.idle why=158 (SPELL_FAILED_VISION_OBSCURED) per bot on The Winter Squall.
.print '== idle why per bot on The Winter Squall'
SELECT b.name, json_extract(e.payload,'$.why') AS why, count(*) FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.type='idle' AND json_extract(e.payload,'$.victim_name')='The Winter Squall' GROUP BY 1,2 ORDER BY 1,2;
-- 2. Damage the mages deal to The Winter Squall.
.print '== damage.done rows per bot on The Winter Squall'
SELECT b.name, count(*), round(sum(json_extract(e.payload,'$.amount'))) FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.subsystem='Combat' AND e.feature='damage' AND e.type='done' AND e.payload LIKE '%Winter Squall%' GROUP BY 1 ORDER BY 1;
-- 1/3/4. interference_close engage and release events, every bot, every target.
.print '== interference_close / interference_release'
SELECT e.t, b.name, json_extract(e.payload,'$.what'), json_extract(e.payload,'$.target'), json_extract(e.payload,'$.aura_id'),
 round(json_extract(e.payload,'$.distance'),1), json_extract(e.payload,'$.reason') FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.feature='spacing' AND json_extract(e.payload,'$.what') IN ('interference_close','interference_release') ORDER BY e.t;
-- Hazard escapes from Harsh Winter.
.print '== Combat.avoid.hazard on Harsh Winter per bot'
SELECT b.name, json_extract(e.payload,'$.what'), count(*) FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.feature='avoid' AND e.payload LIKE '%Harsh Winter%' GROUP BY 1,2 ORDER BY 1;
-- 2. SPELL_FAILED_VISION_OBSCURED (158) refusals per bot, every target.
.print '== Combat.rotation.cast_refused result_id=158 per bot'
SELECT b.name, count(*) FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.type='cast_refused' AND json_extract(e.payload,'$.result_id')=158 GROUP BY 1 ORDER BY 1;
-- 4. Control: no close on a target without interference auras.
.print '== interference_close on a target other than The Winter Squall (control: none)'
SELECT count(*) FROM event e WHERE e.feature='spacing' AND json_extract(e.payload,'$.what')='interference_close'
 AND json_extract(e.payload,'$.target')<>'The Winter Squall';
-- 3/4. Ka mages' posture lines on the control pack after their Squall died.
.print '== Ka mage ranged posture lines on Frostfang after the release'
SELECT b.name, json_extract(e.payload,'$.target'), count(*), round(min(json_extract(e.payload,'$.distance')),1), round(max(json_extract(e.payload,'$.distance')),1)
 FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name LIKE 'Kamage%' AND e.feature='spacing' AND json_extract(e.payload,'$.what')='ranged'
 AND e.t>1796244905353 GROUP BY 1,2;
