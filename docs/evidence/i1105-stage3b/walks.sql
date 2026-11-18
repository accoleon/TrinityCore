-- sqlite3 -header -column bots-events-stage3b.sqlite < walks.sql
.read windows.sql
-- 1. route rows
SELECT strftime('%H:%M:%S',t/1000,'unixepoch') utc, strftime('%H:%M:%S',t/1000-28800,'unixepoch') pst, json_extract(payload,'$.ordinal') ord, json_extract(payload,'$.how') how, json_extract(payload,'$.source') src, json_extract(payload,'$.has_z') has_z, round(json_extract(payload,'$.d2'),2) d2, round(json_extract(payload,'$.dz'),2) dz, json_extract(payload,'$.same_floor') same
FROM event e, win w WHERE w.label='dun' AND e.run_id=w.run AND e.t BETWEEN w.t0 AND w.t1 AND payload LIKE '%route_row_done%' ORDER BY e.id;
-- 2. advancing and gave-up rows
SELECT strftime('%H:%M:%S',t/1000,'unixepoch') utc, json_extract(payload,'$.result') r, json_extract(payload,'$.ordinal') ord, json_extract(payload,'$.anchor') a, json_extract(payload,'$.anchor_has_z') ahz, round(json_extract(payload,'$.anchor_z'),2) az, round(json_extract(payload,'$.d3'),1) d3, round(json_extract(payload,'$.dz'),2) dz
FROM event e, win w WHERE w.label='dun' AND e.run_id=w.run AND e.t BETWEEN w.t0 AND w.t1 AND e.type='drive' AND json_extract(payload,'$.result') IN ('advancing','anchor_gave_up') ORDER BY e.id;
-- 3. dungeon_route steer rejects while stuck at the Courtyard Door (GO 18895 at -242.6, 2159.1, 90.6)
SELECT json_extract(payload,'$.reason') reason, count(*) FROM event e, win w WHERE w.label='dun' AND e.run_id=w.run AND e.t BETWEEN w.t0 AND w.t1 AND e.feature='steer' AND e.type='walk_reject' AND json_extract(payload,'$.caller')='dungeon_route' GROUP BY 1;
-- 4. regression walks c Fanley, f Kevyn, i'' Phillip: outcomes and watchdog changes
SELECT b.name, e.feature, e.type, coalesce(json_extract(payload,'$.outcome'),json_extract(payload,'$.change'),'') what, count(*) n FROM event e JOIN bot b ON b.guid=e.guid, win w WHERE w.label='regress' AND e.run_id=w.run AND e.t BETWEEN w.t0 AND w.t1 AND b.name IN ('Fanley','Kevyn','Phillip') AND ((feature='moveto' AND type='result') OR (feature='executor' AND type='trip_close') OR (feature='step' AND type IN ('done','failed')) OR type='watchdog') GROUP BY 1,2,3,4;
