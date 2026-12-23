-- The hunts of the clean wave: the bots staged with the suffix b. Run on bots-events.sqlite with sqlite3 -readonly -box.
CREATE TEMP VIEW p AS SELECT e.id, e.t, b.name, e.feature f, e.type y, json_extract(e.payload,'$.phase') phase, json_extract(e.payload,'$.why') why,
  json_extract(e.payload,'$.quest') quest, json_extract(e.payload,'$.hunt') hunt, json_extract(e.payload,'$.result') result,
  json_extract(e.payload,'$.ms')/1000.0 s, e.payload FROM event e JOIN bot b USING(guid) WHERE e.subsystem='Prey' AND b.name GLOB 'Prey*d';
.print 'Hunts per bot (seconds)'
SELECT name, max(CASE WHEN quest=91114 THEN s END) AS eversong_s, max(CASE WHEN quest=91119 THEN s END) AS zulaman_s,
  sum(result='done') done, sum(result<>'done') other, sum(json_extract(payload,'$.deaths')) deaths,
  sum(json_extract(payload,'$.timeouts')) timeouts, sum(json_extract(payload,'$.fights_lost')) lost
  FROM p WHERE f='hunt' AND y='end' GROUP BY name;
.print 'Time per hunt and per state inside it (seconds; sum of the state over the hunt)'
WITH k(phase) AS (VALUES ('hunt'),('to_zone'),('hunting'),('to_crystal'),('rest'),('challenge'),('fight'),('turn_in')),
 v AS (SELECT quest, k.phase, CASE k.phase WHEN 'hunt' THEN s ELSE json_extract(payload,'$.'||k.phase||'_ms')/1000.0 END s
   FROM p, k WHERE f='hunt' AND y='end' AND result='done'),
 r AS (SELECT quest, phase, s, row_number() OVER w n, count(*) OVER (PARTITION BY quest, phase) c FROM v WINDOW w AS (PARTITION BY quest, phase ORDER BY s))
SELECT quest, phase, c hunts, round(avg(CASE WHEN n IN ((c+1)/2,(c+2)/2) THEN s END),1) median_s, round(max(s),1) worst_s FROM r GROUP BY quest, phase ORDER BY quest, median_s DESC;
.print 'Time at the table (seconds per visit)'
WITH r AS (SELECT phase, s, row_number() OVER (PARTITION BY phase ORDER BY s) n, count(*) OVER (PARTITION BY phase) c
  FROM p WHERE f='phase' AND y='end' AND phase IN ('to_table','table'))
SELECT phase, c visits, round(avg(CASE WHEN n IN ((c+1)/2,(c+2)/2) THEN s END),1) median_s, round(max(s),1) worst_s FROM r GROUP BY phase;
.print 'Timeouts, deaths, lost fights, skipped objects, failed trips, dropped hunts'
SELECT strftime('%H:%M:%S',t/1000,'unixepoch') utc, name, f||'.'||y event, substr(payload,1,260) payload FROM p
  WHERE y IN ('timeout','death','lost','skipped','failed','dropped','refused') ORDER BY id;
.print 'Last table answer of each bot'
SELECT name, max(id) id, json_extract(payload,'$.passed') passed FROM p WHERE f='table' AND y='no_offer' GROUP BY name;
