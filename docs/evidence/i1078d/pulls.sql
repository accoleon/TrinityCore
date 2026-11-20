-- Item 1078: creatures per pull vs the committed pack, per Shadowfang Keep (map 33) / Stockade (map 34) party.
-- Usage: sqlite3 -readonly <bots-events.sqlite> -cmd "CREATE TEMP TABLE sel(run_id INTEGER, map INTEGER); INSERT INTO sel VALUES (<run_id>, 33);" < pulls.sql
-- A pull window: from a Group.pull.pull result=pulling row to the next result=pulling row of the same group (else the
-- group's Group.run.end, else its last event). Members: the guids of the group's Group.run.enter rows.
-- Per window: pack (the row's `pack`), kills (Group.pull.kill rows of the group: in_pack true / false), deaths and the
-- highest `attackers` on a member's Combat.death.died / Combat.retreat.start row, and the highest `attackers` on a
-- member's Combat.spacing.posture row (the melee posture's live attacker count; the tank's is the pull's fight size).
.headers on
.mode column
DROP TABLE IF EXISTS temp.mem;
-- A guid's membership of a group runs from its first enter row for the group to its first enter row for another
-- group (bots re-queue into new parties), so a death is counted for one party only.
CREATE TEMP TABLE mem AS
  WITH f AS (SELECT e.run_id, e.guid, json_extract(e.payload, '$.group') g, MIN(e.t) t0
             FROM event e JOIN sel s ON s.run_id = e.run_id
             WHERE e.subsystem = 'Group' AND e.feature = 'run' AND e.type = 'enter' AND e.map = s.map AND e.guid IS NOT NULL
             GROUP BY 1, 2, 3)
  SELECT f.*, COALESCE((SELECT MIN(f2.t0) FROM f f2 WHERE f2.run_id = f.run_id AND f2.guid = f.guid AND f2.t0 > f.t0),
                       9e15) t1
  FROM f;
DROP TABLE IF EXISTS temp.gend;
CREATE TEMP TABLE gend AS
  SELECT e.run_id, json_extract(e.payload, '$.group') g, MAX(e.t) t_last,
         MIN(CASE WHEN e.feature = 'run' AND e.type = 'end' THEN e.t END) t_end
  FROM event e JOIN sel s ON s.run_id = e.run_id
  WHERE e.subsystem = 'Group' AND json_extract(e.payload, '$.group') LIKE 'Party-%'
  GROUP BY 1, 2;
DROP TABLE IF EXISTS temp.pw;
CREATE TEMP TABLE pw AS
  SELECT p.run_id, p.g, p.t t0, p.pull_n, p.pack, p.name, p.picker, p.x, p.y,
         COALESCE((SELECT MIN(q.t) FROM event q WHERE q.run_id = p.run_id AND q.subsystem = 'Group' AND q.feature = 'pull'
                     AND q.type = 'pull' AND json_extract(q.payload, '$.result') = 'pulling'
                     AND json_extract(q.payload, '$.group') = p.g AND q.t > p.t),
                  (SELECT COALESCE(ge.t_end, ge.t_last) FROM gend ge WHERE ge.run_id = p.run_id AND ge.g = p.g)) t1
  FROM (SELECT e.run_id, e.t, json_extract(e.payload, '$.group') g, json_extract(e.payload, '$.pull_n') pull_n,
               json_extract(e.payload, '$.pack') pack, json_extract(e.payload, '$.name') name,
               json_extract(e.payload, '$.picker') picker, e.x, e.y
        FROM event e JOIN sel s ON s.run_id = e.run_id
        WHERE e.subsystem = 'Group' AND e.feature = 'pull' AND e.type = 'pull' AND e.map = s.map
          AND json_extract(e.payload, '$.result') = 'pulling') p;
DROP TABLE IF EXISTS temp.pull;
CREATE TEMP TABLE pull AS
  SELECT w.*,
    (SELECT COUNT(*) FROM event k WHERE k.run_id = w.run_id AND k.subsystem = 'Group' AND k.feature = 'pull' AND k.type = 'kill'
       AND json_extract(k.payload, '$.group') = w.g AND k.t >= w.t0 AND k.t < w.t1) kills,
    (SELECT COUNT(*) FROM event k WHERE k.run_id = w.run_id AND k.subsystem = 'Group' AND k.feature = 'pull' AND k.type = 'kill'
       AND json_extract(k.payload, '$.group') = w.g AND k.t >= w.t0 AND k.t < w.t1 AND json_extract(k.payload, '$.in_pack') = 0) extra,
    (SELECT COUNT(*) FROM event d JOIN mem m ON m.run_id = d.run_id AND m.guid = d.guid AND m.g = w.g AND d.t >= m.t0 AND d.t < m.t1
       WHERE d.run_id = w.run_id AND d.subsystem = 'Combat' AND d.feature = 'death' AND d.type = 'died'
         AND d.t >= w.t0 AND d.t < w.t1 AND json_extract(d.payload, '$.dungeon_map') = (SELECT map FROM sel LIMIT 1)) deaths,
    (SELECT MAX(json_extract(d.payload, '$.attackers')) FROM event d JOIN mem m ON m.run_id = d.run_id AND m.guid = d.guid AND m.g = w.g AND d.t >= m.t0 AND d.t < m.t1
       WHERE d.run_id = w.run_id AND d.subsystem = 'Combat'
         AND ((d.feature = 'death' AND d.type = 'died') OR (d.feature = 'retreat' AND d.type = 'start'))
         AND d.t >= w.t0 AND d.t < w.t1 AND d.map = (SELECT map FROM sel LIMIT 1)) max_att_death,
    (SELECT MAX(json_extract(d.payload, '$.attackers')) FROM event d JOIN mem m ON m.run_id = d.run_id AND m.guid = d.guid AND m.g = w.g AND d.t >= m.t0 AND d.t < m.t1
       WHERE d.run_id = w.run_id AND d.subsystem = 'Combat' AND d.feature = 'spacing' AND d.type = 'posture'
         AND json_type(d.payload, '$.attackers') = 'integer' AND d.t >= w.t0 AND d.t < w.t1 AND d.map = (SELECT map FROM sel LIMIT 1)) max_att_posture,
    (SELECT COUNT(*) FROM event x WHERE x.run_id = w.run_id AND x.subsystem = 'Group' AND x.feature = 'wipe' AND x.type = 'wipe'
       AND json_extract(x.payload, '$.result') = 'detected' AND json_extract(x.payload, '$.group') = w.g
       AND x.t >= w.t0 AND x.t < w.t1) wipes
  FROM pw w;

SELECT '== per pull' AS section;
SELECT g, pull_n, picker, name, pack, kills, extra, kills - extra in_pack, deaths, max_att_death, max_att_posture, wipes,
       ROUND((t1 - t0) / 1000.0) secs
FROM pull ORDER BY g, t0;

SELECT '== per party (medians by ordered middle)' AS section;
WITH s AS (
  SELECT g, kills, pack, max_att_posture, ROW_NUMBER() OVER (PARTITION BY g ORDER BY kills) rk,
         ROW_NUMBER() OVER (PARTITION BY g ORDER BY max_att_posture) ra, COUNT(*) OVER (PARTITION BY g) n
  FROM pull)
SELECT g, MAX(n) pulls,
  (SELECT AVG(kills) FROM s s2 WHERE s2.g = s.g AND s2.rk IN ((s2.n + 1) / 2, (s2.n + 2) / 2)) med_kills,
  (SELECT AVG(max_att_posture) FROM s s2 WHERE s2.g = s.g AND s2.ra IN ((s2.n + 1) / 2, (s2.n + 2) / 2)) med_att_posture,
  (SELECT MAX(kills) FROM pull p WHERE p.g = s.g) worst_kills,
  (SELECT MAX(max_att_posture) FROM pull p WHERE p.g = s.g) worst_att_posture,
  (SELECT MAX(pack) FROM pull p WHERE p.g = s.g) max_pack,
  (SELECT SUM(extra) FROM pull p WHERE p.g = s.g) extra_kills,
  (SELECT SUM(kills) FROM pull p WHERE p.g = s.g) window_kills,
  (SELECT SUM(kills > pack) FROM pull p WHERE p.g = s.g) pulls_over_pack,
  (SELECT SUM(max_att_posture > pack) FROM pull p WHERE p.g = s.g) att_over_pack
FROM s GROUP BY g;

SELECT '== pooled' AS section;
WITH s AS (SELECT kills, max_att_posture, pack, ROW_NUMBER() OVER (ORDER BY kills) rk,
                  ROW_NUMBER() OVER (ORDER BY max_att_posture) ra, COUNT(*) OVER () n FROM pull)
SELECT MAX(n) pulls,
  (SELECT AVG(kills) FROM s WHERE rk IN ((n + 1) / 2, (n + 2) / 2)) med_kills,
  (SELECT AVG(max_att_posture) FROM s WHERE ra IN ((n + 1) / 2, (n + 2) / 2)) med_att_posture,
  (SELECT AVG(pack) FROM pull) mean_pack, MAX(kills) worst_kills, MAX(max_att_posture) worst_att_posture,
  (SELECT SUM(kills > pack) FROM pull) pulls_over_pack, (SELECT SUM(extra) FROM pull) extra_kills,
  (SELECT SUM(kills) FROM pull) window_kills, (SELECT SUM(max_att_posture > pack) FROM pull) att_over_pack,
  (SELECT COUNT(*) FROM pull WHERE max_att_posture IS NOT NULL) pulls_with_att
FROM s;

SELECT '== pulls by picker' AS section;
SELECT picker, COUNT(*) pulls, ROUND(AVG(pack), 2) mean_pack, ROUND(AVG(kills), 2) mean_kills, SUM(extra) extra_kills,
       SUM(max_att_posture > pack) att_over_pack, SUM(deaths) deaths
FROM pull GROUP BY picker;

SELECT '== pull ends: gave_up by why' AS section;
SELECT json_extract(payload, '$.why') why, COUNT(*) n FROM event
WHERE run_id IN (SELECT run_id FROM sel) AND subsystem = 'Group' AND feature = 'pull' AND type = 'pull'
  AND json_extract(payload, '$.result') = 'gave_up' AND map = (SELECT map FROM sel LIMIT 1) GROUP BY 1;

SELECT '== deaths in the dungeon (attackers), per party' AS section;
SELECT m.g, COUNT(*) deaths, GROUP_CONCAT(json_extract(d.payload, '$.attackers'), ',') attackers,
       GROUP_CONCAT(DISTINCT json_extract(d.payload, '$.killer_name')) killers
FROM event d JOIN mem m ON m.run_id = d.run_id AND m.guid = d.guid AND d.t >= m.t0 AND d.t < m.t1
WHERE d.subsystem = 'Combat' AND d.feature = 'death' AND d.type = 'died' AND d.map = (SELECT map FROM sel LIMIT 1)
  AND d.run_id IN (SELECT run_id FROM sel)
GROUP BY m.g;

SELECT '== deaths: pooled median attackers' AS section;
WITH d AS (SELECT json_extract(payload, '$.attackers') a FROM event
           WHERE subsystem = 'Combat' AND feature = 'death' AND type = 'died' AND map = (SELECT map FROM sel LIMIT 1)
             AND run_id IN (SELECT run_id FROM sel)
             AND EXISTS (SELECT 1 FROM mem m WHERE m.run_id = event.run_id AND m.guid = event.guid AND event.t >= m.t0)),
     r AS (SELECT a, ROW_NUMBER() OVER (ORDER BY a) rn, COUNT(*) OVER () n FROM d)
SELECT MAX(n) deaths, (SELECT AVG(a) FROM r WHERE rn IN ((n + 1) / 2, (n + 2) / 2)) median_attackers, MAX(a) max_attackers FROM r;

SELECT '== wipes and run ends' AS section;
SELECT json_extract(payload, '$.group') g, type, json_extract(payload, '$.result') result,
       json_extract(payload, '$.ended_by') ended_by, json_extract(payload, '$.done') done, json_extract(payload, '$.total') total,
       json_extract(payload, '$.pulls') pulls, json_extract(payload, '$.deaths') deaths, json_extract(payload, '$.seconds') secs,
       strftime('%H:%M:%S', t / 1000, 'unixepoch') utc
FROM event WHERE run_id IN (SELECT run_id FROM sel) AND subsystem = 'Group' AND map = (SELECT map FROM sel LIMIT 1)
  AND ((feature = 'wipe' AND type = 'wipe' AND json_extract(payload, '$.result') = 'detected') OR (feature = 'run' AND type = 'end'))
GROUP BY g, type, t ORDER BY g, t;

SELECT '== acceptance: median fight size (max posture attackers per pull) vs median pack, per party and pooled' AS section;
WITH a AS (SELECT g, pack, max_att_posture att FROM pull WHERE max_att_posture IS NOT NULL),
     rp AS (SELECT g, pack, ROW_NUMBER() OVER (PARTITION BY g ORDER BY pack) r, COUNT(*) OVER (PARTITION BY g) n FROM a),
     ra AS (SELECT g, att, ROW_NUMBER() OVER (PARTITION BY g ORDER BY att) r, COUNT(*) OVER (PARTITION BY g) n FROM a),
     pp AS (SELECT pack, ROW_NUMBER() OVER (ORDER BY pack) r, COUNT(*) OVER () n FROM a),
     pa AS (SELECT att, ROW_NUMBER() OVER (ORDER BY att) r, COUNT(*) OVER () n FROM a)
SELECT g, (SELECT AVG(pack) FROM rp WHERE rp.g = x.g AND r IN ((n + 1) / 2, (n + 2) / 2)) med_pack,
          (SELECT AVG(att) FROM ra WHERE ra.g = x.g AND r IN ((n + 1) / 2, (n + 2) / 2)) med_attackers,
          (SELECT COUNT(*) FROM a WHERE a.g = x.g) pulls
FROM (SELECT DISTINCT g FROM a) x
UNION ALL
SELECT 'pooled', (SELECT AVG(pack) FROM pp WHERE r IN ((n + 1) / 2, (n + 2) / 2)),
       (SELECT AVG(att) FROM pa WHERE r IN ((n + 1) / 2, (n + 2) / 2)), (SELECT COUNT(*) FROM a);

SELECT '== item 1078b: fight size distribution per party and pooled (pulls with a posture attackers read)' AS section;
WITH a AS (SELECT g, pack, max_att_posture att, kills FROM pull WHERE max_att_posture IS NOT NULL),
     r AS (SELECT g, att, ROW_NUMBER() OVER (PARTITION BY g ORDER BY att) rn, COUNT(*) OVER (PARTITION BY g) n FROM a),
     rp AS (SELECT att, ROW_NUMBER() OVER (ORDER BY att) rn, COUNT(*) OVER () n FROM a)
SELECT g, COUNT(*) pulls, ROUND(AVG(att), 2) mean_att, ROUND(AVG(pack), 2) mean_pack,
       (SELECT att FROM r WHERE r.g = a.g AND rn = MAX(1, CAST(0.9 * n AS INTEGER))) p90_att, MAX(att) max_att,
       SUM(att > pack) att_over_pack, SUM(att >= 6) att_6_plus, ROUND(AVG(kills), 2) mean_kills
FROM a GROUP BY g
UNION ALL
SELECT 'pooled', COUNT(*), ROUND(AVG(att), 2), ROUND(AVG(pack), 2),
       (SELECT att FROM rp WHERE rn = MAX(1, CAST(0.9 * n AS INTEGER))), MAX(att), SUM(att > pack), SUM(att >= 6),
       ROUND(AVG(kills), 2)
FROM a;
