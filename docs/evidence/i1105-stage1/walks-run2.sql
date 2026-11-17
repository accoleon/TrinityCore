-- Second run. sqlite3 -header bots-events-run2.sqlite < walks-run2.sql
-- run_id 4 = bots tip 631fdb8f8f21 (old gain test), run_id 6 = dcfd99d296 (fixed).
-- Watchdog fires per run and bot (walk bots: Kevyn f, Tavrel a, Gwenrik b, Fanley c, Halsey d, Phillip e).
SELECT e.run_id, b.name, COUNT(*) AS fired FROM event e JOIN bot b ON b.guid=e.guid
WHERE e.type='watchdog' AND json_extract(payload,'$.change')='fired' AND e.run_id IN (4,6) GROUP BY 1,2;
-- Walk f baseline (run 4): Kevyn in Jangolode Mine, step 40 (talk Jimb "Candles" McHannigan 42498): blocked, fired, hop_failed.
SELECT e.id, e.type, substr(payload,1,300) FROM event e JOIN bot b ON b.guid=e.guid
WHERE b.name='Kevyn' AND e.run_id=4 AND e.id BETWEEN 10805 AND 11068
  AND (e.type IN ('trip_open','blocked','trip_close') OR json_extract(payload,'$.change')='fired');
-- Walk f fixed (run 6): capped_path legs, away_leg rebases, hop_done, the turn-in to 42498.
SELECT e.id, e.feature, e.type, round(e.z,2) AS z, json_extract(payload,'$.far_plan') AS far_plan, json_extract(payload,'$.why') AS why,
  json_extract(payload,'$.change') AS change, json_extract(payload,'$.entry') AS entry
FROM event e JOIN bot b ON b.guid=e.guid
WHERE b.name='Kevyn' AND e.run_id=6 AND e.id BETWEEN 14758 AND 15628
  AND ((e.feature='steer' AND e.type='leg' AND payload LIKE '%"caller":"router"%') OR e.type IN ('hop_done','trip_close','turned_in')
       OR (e.type='watchdog' AND json_extract(payload,'$.change') IN ('rebase','fired')));
-- Walks a (Tavrel trip 9 hop 1; Phillip trips 11, 13), d (Halsey trip 10), f (Kevyn trip 2): hop_done and distinct leg ends.
SELECT b.name, json_extract(payload,'$.trip_no') AS trip, json_extract(payload,'$.hop') AS hop, json_extract(payload,'$.kind') AS kind,
  json_extract(payload,'$.how') AS how, json_extract(payload,'$.ms') AS ms, e.map, round(e.z,2) AS z
FROM event e JOIN bot b ON b.guid=e.guid WHERE e.run_id=6 AND e.type='hop_done'
  AND ((b.name='Kevyn' AND json_extract(payload,'$.trip_no')=2) OR (b.name='Tavrel' AND json_extract(payload,'$.trip_no')=9)
    OR (b.name='Phillip' AND json_extract(payload,'$.trip_no') IN (11,13)) OR (b.name='Halsey' AND json_extract(payload,'$.trip_no')=10));
SELECT b.name, json_extract(payload,'$.trip_no') AS trip, COUNT(*) AS legs,
  COUNT(DISTINCT round(json_extract(payload,'$.end_x'),0)||','||round(json_extract(payload,'$.end_y'),0)||','||round(json_extract(payload,'$.end_z'),0)) AS distinct_ends
FROM event e JOIN bot b ON b.guid=e.guid WHERE e.run_id=6 AND e.feature='executor' AND e.type='move'
  AND ((b.name='Kevyn' AND json_extract(payload,'$.trip_no')=2) OR (b.name='Tavrel' AND json_extract(payload,'$.trip_no')=9)
    OR (b.name='Phillip' AND json_extract(payload,'$.trip_no') IN (11,13)) OR (b.name='Halsey' AND json_extract(payload,'$.trip_no')=10))
GROUP BY 1,2;
-- Walks b (Gwenrik, ship 2 deck <-> 36399's spawn) and c (Fanley, z-only re-aim in the Lion's Pride Inn).
SELECT b.name, e.id, e.feature, e.type, round(e.x,2) AS x, round(e.y,2) AS y, round(e.z,2) AS z, json_extract(payload,'$.dst_z') AS dst_z,
  json_extract(payload,'$.leg_z') AS leg_z, json_extract(payload,'$.outcome') AS outcome
FROM event e JOIN bot b ON b.guid=e.guid WHERE e.run_id=6
  AND ((b.name='Gwenrik' AND e.id BETWEEN 17056 AND 17610) OR (b.name='Fanley' AND e.id BETWEEN 18279 AND 18360))
  AND ((e.feature='steer' AND e.type IN ('moveto','leg')) OR (e.feature='moveto' AND e.type IN ('start','result')));
