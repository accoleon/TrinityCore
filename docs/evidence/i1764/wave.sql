-- Per party (instance) of one wave: boss encounters, the run's end, every guide step give-up and the steer rows at the
-- rock lip under The Hoardmonger's terrace, for the event log's latest worldserver run (run_id). Run: sqlite3 -header -column bots-events.sqlite < wave.sql
.print '== encounters (per instance) =='
SELECT instance_id, name, result, (ended_ms - opened_ms) / 1000 AS fight_s FROM encounter WHERE map = 2825 AND run_id = (SELECT max(run_id) FROM run) ORDER BY instance_id, opened_ms;
.print '== run.end =='
SELECT json_extract(payload, '$.instance_id') AS inst, json_extract(payload, '$.ended_by') AS ended_by, json_extract(payload, '$.pulls') AS pulls,
       json_extract(payload, '$.killed') AS killed, json_extract(payload, '$.deaths') AS deaths, json_extract(payload, '$.wipes') AS wipes,
       json_extract(payload, '$.seconds') AS seconds, json_extract(payload, '$.done') || '/' || json_extract(payload, '$.total') AS bosses
FROM event WHERE run_id = (SELECT max(run_id) FROM run) AND subsystem = 'Group' AND feature = 'run' AND type = 'end' AND json_extract(payload, '$.lfg_dungeon') = 3051 ORDER BY inst;
.print '== Guide.step.failed (map 2825) =='
SELECT json_extract(payload, '$.instance_id') AS inst, json_extract(payload, '$.step') AS step, json_extract(payload, '$.npc_name') AS npc,
       json_extract(payload, '$.reason') AS reason, json_extract(payload, '$.idle_s') AS idle_s, json_extract(payload, '$.then') AS then_
FROM event WHERE run_id = (SELECT max(run_id) FROM run) AND map = 2825 AND subsystem = 'Guide' AND feature = 'step' AND type = 'failed' ORDER BY t;
.print '== Guide.step.failed reason no_progress, count =='
SELECT count(*) AS no_progress FROM event WHERE run_id = (SELECT max(run_id) FROM run) AND map = 2825 AND subsystem = 'Guide' AND feature = 'step' AND type = 'failed'
  AND json_extract(payload, '$.reason') = 'no_progress';
.print '== dungeon_guide steer rows near the lip (4205..4245, -5205..-5170), by kind =='
SELECT b.name, e.type, json_extract(e.payload, '$.candidate') AS candidate, json_extract(e.payload, '$.reason') AS reason,
       json_extract(e.payload, '$.far_plan') AS far_plan, count(*) AS n
FROM event e JOIN bot b ON b.guid = e.guid
WHERE e.run_id = (SELECT max(run_id) FROM run) AND e.map = 2825 AND e.subsystem = 'Travel' AND e.feature = 'steer' AND json_extract(e.payload, '$.caller') = 'dungeon_guide'
  AND e.x BETWEEN 4205 AND 4245 AND e.y BETWEEN -5205 AND -5170 AND e.type IN ('walk_reject', 'blocked', 'walk_escape', 'leg')
GROUP BY 1, 2, 3, 4, 5 ORDER BY 1, 2;
.print '== avoid_path legs (any caller) =='
SELECT b.name, json_extract(e.payload, '$.caller') AS caller, count(*) AS legs, min(round(e.x, 1)) AS min_x, max(round(e.x, 1)) AS max_x
FROM event e JOIN bot b ON b.guid = e.guid
WHERE e.run_id = (SELECT max(run_id) FROM run) AND e.subsystem = 'Travel' AND e.type = 'leg' AND json_extract(e.payload, '$.far_plan') = 'avoid_path' GROUP BY 1, 2;
