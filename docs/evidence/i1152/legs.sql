-- Item 1152. sqlite3 -readonly -header -column <events.sqlite> < legs.sql
-- Runs of consecutive Travel.steer.leg rows to one leg end (leg_x, leg_y), per bot and event-log run; the bug is a run of
-- thousands at one end with the bot unmoved. Then every Travel.moveto.result, and the item's leg fields.
WITH l AS (SELECT e.id, e.run_id, b.name, round(json_extract(e.payload,'$.leg_x'),1)||','||round(json_extract(e.payload,'$.leg_y'),1) AS k
           FROM event e JOIN bot b ON b.guid=e.guid WHERE e.feature='steer' AND e.type='leg'),
     g AS (SELECT id, run_id, name, k, row_number() OVER (PARTITION BY run_id, name ORDER BY id)
                  - row_number() OVER (PARTITION BY run_id, name, k ORDER BY id) AS grp FROM l)
SELECT run_id, name, k AS leg_end, count(*) AS n, min(id) AS first_id, max(id) AS last_id FROM g
GROUP BY run_id, name, k, grp HAVING count(*) > 20 ORDER BY n DESC LIMIT 20;

SELECT e.run_id, e.id, b.name, strftime('%H:%M:%S', e.t/1000, 'unixepoch') AS utc, json_extract(e.payload,'$.outcome') AS outcome,
  json_extract(e.payload,'$.legs') AS legs, json_extract(e.payload,'$.ms') AS ms, round(e.x,1) AS x, round(e.y,1) AS y, round(e.z,1) AS z
FROM event e JOIN bot b ON b.guid=e.guid WHERE e.feature='moveto' AND e.type='result' ORDER BY e.id;

SELECT e.run_id, b.name, count(*) AS legs, sum(json_extract(e.payload,'$.seg_dropped') > 0) AS legs_with_dropped,
  sum(json_extract(e.payload,'$.seg_dropped')) AS points_dropped, sum(json_extract(e.payload,'$.surface_leg')='spline_dead') AS spline_dead,
  max(json_extract(e.payload,'$.dead_legs')) AS max_dead_legs, round(min(json_extract(e.payload,'$.seg_min')),3) AS min_seg
FROM event e JOIN bot b ON b.guid=e.guid WHERE e.feature='steer' AND e.type='leg' GROUP BY e.run_id, b.name ORDER BY e.run_id, b.name;
