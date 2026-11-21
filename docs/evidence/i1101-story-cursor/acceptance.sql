-- item 1101: read with sqlite3 -readonly stacks/active/slice-i1101/logs/worldserver/bots-events.sqlite < this file
-- bots: 17 Yves (case A), 9 Halsey (cases B, C), 10 Fanley (other pool bot)
.mode list
.separator ' | '
SELECT '== case login windows: attached, cursor resumed/dropped, first step.open, quest given_up ==';
SELECT 'case ' || c.name, e.id, e.run_id, datetime(e.t/1000,'unixepoch') AS utc, e.subsystem||'.'||e.feature||'.'||e.type, e.map,
       round(e.x,1), round(e.y,1), round(e.z,1), substr(e.payload,1,230)
FROM (SELECT 'A' AS name, 17 AS guid, 2629 AS from_id, 2700 AS to_id
      UNION ALL SELECT 'B', 9, 3403, 3770
      UNION ALL SELECT 'C', 9, 3787, 999999999) c
JOIN event e ON e.guid = c.guid AND e.id >= c.from_id AND e.id < c.to_id
WHERE (e.subsystem='Pool' AND e.feature='login' AND e.type='attached')
   OR (e.subsystem='Guide' AND e.feature='cursor' AND e.type IN ('resumed','dropped'))
   OR (e.subsystem='Guide' AND e.feature='quest' AND e.type='given_up')
   OR (e.subsystem='Guide' AND e.feature='step' AND e.type='open'
       AND e.id = (SELECT MIN(id) FROM event x WHERE x.guid=c.guid AND x.id>=c.from_id AND x.subsystem='Guide' AND x.feature='step' AND x.type='open'))
ORDER BY e.id;
SELECT '== Guide.cursor.dropped / Guide.quest.given_up after each case login (expect 0) ==';
SELECT 'A Yves', (SELECT COUNT(*) FROM event WHERE guid=17 AND id>=2629 AND subsystem='Guide' AND ((feature='cursor' AND type='dropped') OR (feature='quest' AND type='given_up')));
SELECT 'B+C Halsey', (SELECT COUNT(*) FROM event WHERE guid=9 AND id>=3403 AND subsystem='Guide' AND ((feature='cursor' AND type='dropped') OR (feature='quest' AND type='given_up')));
SELECT '== Halsey resume after the fix: off-map |only if rows skipped (run 3) ==';
SELECT id, run_id, subsystem||'.'||feature||'.'||type, map, substr(payload,1,200) FROM event WHERE guid=9 AND id BETWEEN 2492 AND 2496 ORDER BY id;
SELECT '== Fanley (other pool bot) Guide.selection.selected / cursor per run ==';
SELECT run_id, id, datetime(t/1000,'unixepoch'), feature||'.'||type, substr(payload,1,170) FROM event
WHERE guid=10 AND subsystem='Guide' AND ((feature='selection' AND type='selected') OR (feature='cursor' AND type IN ('resumed','dropped'))) ORDER BY id;
SELECT '== run 5 (binary a061c52f22e7): resumes of Halsey, Fanley, Yves after the rebuild restart ==';
SELECT guid, id, run_id, feature||'.'||type, map, round(x), round(y), substr(payload,1,170) FROM event
WHERE run_id=5 AND guid IN (9,10,17) AND subsystem='Guide' AND ((feature='cursor' AND type IN ('resumed','dropped')) OR (feature='quest' AND type='given_up')) ORDER BY id;
SELECT '== supplementary (not a task case): Halsey teleported to Stormwind map 0, relogged, resumed ==';
SELECT id, subsystem||'.'||feature||'.'||type, map, round(x), round(y), substr(payload,1,330) FROM event
WHERE guid=9 AND id BETWEEN 4621 AND 4808 AND ((subsystem='Travel' AND feature='plan') OR (subsystem='Guide' AND type IN ('resumed','dropped','selected','failed')) OR (subsystem='Pool' AND type IN ('parked','released','logout'))) ORDER BY id;
