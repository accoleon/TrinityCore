-- Item 833 acceptance queries. Run: sqlite3 -readonly stacks/active/slice-i833/logs/worldserver/bots-events.sqlite < stage-a.sql
-- The Stage A run is the run.enter what=start row of the current run_id; "the five" are its run.enter what=member bots.
.headers on
.mode list
.separator ' | '
-- Pick the run: the run_id (one boot) and which run.enter what=start row of it (0 = the boot's first run).
CREATE TEMP VIEW r AS SELECT 7 AS id, 0 AS nth;
CREATE TEMP VIEW g AS SELECT json_extract(payload,'$.group') AS grp, json_extract(payload,'$.instance_id') AS inst, t AS t0
  FROM event WHERE run_id = (SELECT id FROM r) AND feature = 'run' AND type = 'enter' AND json_extract(payload,'$.what') = 'start'
  ORDER BY t LIMIT 1 OFFSET (SELECT nth FROM r);
CREATE TEMP VIEW five AS SELECT DISTINCT guid FROM event WHERE run_id = (SELECT id FROM r) AND feature = 'run' AND type = 'enter'
  AND json_extract(payload,'$.what') = 'member' AND json_extract(payload,'$.group') = (SELECT grp FROM g);
-- the run's rows: every Group row and dungeon Guide.step row of the five, plus the group-level rows of its group, from the
-- five's last finder.candidate verdict=candidate row before the run's start on (Stage B and C ran earlier in run 7)
CREATE TEMP VIEW a AS SELECT e.* FROM event e WHERE e.run_id = (SELECT id FROM r)
  AND e.t >= (SELECT MIN(tc) FROM (SELECT guid, MAX(t) AS tc FROM event WHERE run_id = (SELECT id FROM r) AND feature = 'finder'
    AND type = 'candidate' AND json_extract(payload,'$.verdict') = 'candidate' AND t <= (SELECT t0 FROM g)
    AND guid IN (SELECT guid FROM five) GROUP BY guid))
  AND (e.subsystem = 'Group' OR (e.subsystem = 'Guide' AND e.feature = 'step' AND json_extract(e.payload,'$.group') IS NOT NULL))
  AND (e.guid IN (SELECT guid FROM five) OR e.guid IS NULL)
  -- the run's own group, or no group yet before the run started (the finder rows that formed it)
  AND (json_extract(e.payload,'$.group') = (SELECT grp FROM g)
       OR (COALESCE(json_extract(e.payload,'$.group'),'') = '' AND e.guid IS NOT NULL AND e.t <= (SELECT t0 FROM g)));
CREATE TEMP VIEW tend AS SELECT MAX(t) AS t1 FROM a WHERE feature = 'run' AND type = 'leave' AND json_extract(payload,'$.group') = (SELECT grp FROM g);

.print == 1a. Timeline A: first row of each type per bot (t, id order)
SELECT strftime('%H:%M:%f', MIN(t)/1000.0, 'unixepoch') AS utc, MIN(id) AS id, subsystem||'.'||feature||'.'||type AS ev, COALESCE(b.name,'(group)') AS bot,
  json_extract(payload,'$.group') AS grp, json_extract(payload,'$.instance_id') AS inst,
  COALESCE(json_extract(payload,'$.result'), json_extract(payload,'$.ended_by'), json_extract(payload,'$.what'), json_extract(payload,'$.verdict'), json_extract(payload,'$.state'), '') AS what,
  COUNT(*) AS n
FROM a LEFT JOIN bot b USING (guid) WHERE t <= (SELECT t1 FROM tend)
GROUP BY ev, bot, what ORDER BY MIN(t), MIN(id);

.print == 1b. one group and one instance_id from the first run.enter to the last run.leave
SELECT COUNT(DISTINCT json_extract(payload,'$.group')) AS groups, COUNT(DISTINCT json_extract(payload,'$.instance_id')) AS instances,
  MIN(json_extract(payload,'$.instance_id')) AS min_inst, COUNT(*) AS rows
FROM a WHERE t >= (SELECT MIN(t) FROM a WHERE feature='run' AND type='enter') AND t <= (SELECT t1 FROM tend);

.print == 1c. the order of the end: run.end and every member's run.leave
SELECT id, strftime('%H:%M:%f', t/1000.0, 'unixepoch') AS utc, feature||'.'||type AS ev, COALESCE(b.name,'(group)') AS bot,
  COALESCE(json_extract(payload,'$.ended_by'), json_extract(payload,'$.result')) AS what, json_extract(payload,'$.killed') AS killed
FROM a LEFT JOIN bot b USING (guid) WHERE feature = 'run' AND type IN ('end','leave') ORDER BY t, id;

.print == 2. instance oracle: finder.* and run.enter/end/leave rows off LFGDungeons 12 (map 34, difficulty 1, 5, dungeon)
SELECT COUNT(*) AS rows, SUM(json_extract(payload,'$.lfg_dungeon') IS NOT 12 OR json_extract(payload,'$.map') IS NOT 34
  OR json_extract(payload,'$.difficulty') IS NOT 1 OR json_extract(payload,'$.group_size') IS NOT 5
  OR json_extract(payload,'$.instance_type') IS NOT 'dungeon') AS mismatches
FROM a WHERE feature = 'finder' OR (feature = 'run' AND type IN ('enter','end','leave'));
SELECT inst AS run_enter_instance_id FROM g;

.print == 3. kill oracle: pull.kill entries (checked against world.creature map 34) and the last kill_n vs run.end killed
SELECT GROUP_CONCAT(DISTINCT json_extract(payload,'$.entry')) AS kill_entries, COUNT(*) AS kills FROM a WHERE feature='pull' AND type='kill'
  AND json_extract(payload,'$.group') = (SELECT grp FROM g);
SELECT (SELECT MAX(json_extract(payload,'$.kill_n')) FROM a WHERE feature='pull' AND type='kill' AND json_extract(payload,'$.group') = (SELECT grp FROM g)) AS last_kill_n,
  (SELECT json_extract(payload,'$.killed') FROM a WHERE feature='run' AND type='end') AS run_end_killed;

.print == 4a. volume: finder.candidate rows per bot vs distinct (dungeon, verdict, reason) tuples and changes
WITH c AS (SELECT guid, t, id, json_extract(payload,'$.dungeon')||'|'||json_extract(payload,'$.verdict')||'|'||json_extract(payload,'$.reason')||'|'||COALESCE(json_extract(payload,'$.detail'),'') AS k
  FROM event WHERE run_id = (SELECT id FROM r) AND feature='finder' AND type='candidate' AND guid IN (SELECT guid FROM five)),
     l AS (SELECT guid, k, LAG(k) OVER (PARTITION BY guid ORDER BY t, id) AS prev FROM c)
SELECT b.name, COUNT(*) AS rows, COUNT(DISTINCT k) AS distinct_tuples, SUM(prev IS NOT NULL AND prev = k) AS repeats_of_previous
FROM l JOIN bot b USING (guid) GROUP BY b.name;
.print == 4b. volume: follow.follow consecutive rows with the same (target, state) per bot (expect 0)
WITH f AS (SELECT guid, json_extract(payload,'$.state')||'|'||json_extract(payload,'$.target_guid') AS k,
  LAG(json_extract(payload,'$.state')||'|'||json_extract(payload,'$.target_guid')) OVER (PARTITION BY guid ORDER BY t, id) AS prev
  FROM event WHERE run_id = (SELECT id FROM r) AND feature='follow' AND type='follow')
SELECT COALESCE(b.name,'(all)') AS name, COUNT(*) AS rows, SUM(prev = k) AS same_as_previous FROM f LEFT JOIN bot b USING (guid) GROUP BY b.name;

.print == 5a. Stage B: invite.invite rows
SELECT e.id, strftime('%H:%M:%f', t/1000.0, 'unixepoch') AS utc, b.name, payload FROM event e JOIN bot b USING (guid)
WHERE run_id = (SELECT id FROM r) AND feature='invite';
.print == 5b. Stage C: the parked bot rows (finder.stale / run.leave not of the Stage A group, wedge.wedge)
SELECT e.id, strftime('%H:%M:%f', t/1000.0, 'unixepoch') AS utc, b.name, feature||'.'||type AS ev, payload FROM event e LEFT JOIN bot b USING (guid)
WHERE run_id = (SELECT id FROM r) AND (feature='wedge' OR (feature='finder' AND type='stale')
  OR (feature='run' AND type='leave' AND json_extract(payload,'$.why') = 'parked') OR (feature='run' AND type='leave' AND json_extract(payload,'$.why') LIKE 'while parked%'))
ORDER BY t, id;

.print == 7. Debug.eventlog.dropped this run
SELECT COUNT(*) AS dropped_rows FROM event WHERE run_id = (SELECT id FROM r) AND subsystem='Debug' AND feature='eventlog' AND type='dropped';
