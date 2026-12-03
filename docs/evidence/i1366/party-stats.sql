-- Per party: deaths (member, killing spell, amount), healer effective healing and top 3 heal spells (run entry to Sentinel kill).
.mode list
.separator ' | '
CREATE TEMP TABLE m AS SELECT guid, name, substr(name,1,2) AS p FROM bot WHERE name GLOB 'Q[a-g]*';
CREATE TEMP TABLE w AS SELECT m.p,
  (SELECT MIN(e.t) FROM event e JOIN m x ON x.guid=e.guid AND x.p=m.p WHERE e.feature='run' AND e.type='enter') AS t0,
  (SELECT MIN(e.t) FROM event e JOIN m x ON x.guid=e.guid AND x.p=m.p WHERE e.feature='pull' AND e.type='kill' AND json_extract(e.payload,'$.entry')=244100) AS t1
  FROM m GROUP BY m.p;
SELECT 'death', m.p, m.name, e.t - w.t0, json_extract(e.payload,'$.source'), json_extract(e.payload,'$.spell'), json_extract(e.payload,'$.original')
  FROM event e JOIN m ON m.guid=e.guid JOIN w ON w.p=m.p
  WHERE e.feature='damage' AND e.type='taken' AND json_extract(e.payload,'$.killed')=1 AND e.t BETWEEN w.t0 AND w.t1 ORDER BY m.p, e.t;
SELECT 'heal_total', m.p, m.name, SUM(json_extract(e.payload,'$.effective')), SUM(json_extract(e.payload,'$.overheal'))
  FROM event e JOIN m ON m.guid=e.guid JOIN w ON w.p=m.p
  WHERE m.name GLOB 'Q?heal' AND e.feature='heal' AND e.type='done' AND e.t BETWEEN w.t0 AND w.t1 GROUP BY m.p;
SELECT 'heal_spell', p, name, spell, eff FROM (
  SELECT m.p, m.name, json_extract(e.payload,'$.spell') AS spell, SUM(json_extract(e.payload,'$.effective')) AS eff,
    ROW_NUMBER() OVER (PARTITION BY m.p ORDER BY SUM(json_extract(e.payload,'$.effective')) DESC) AS rk
  FROM event e JOIN m ON m.guid=e.guid JOIN w ON w.p=m.p
  WHERE m.name GLOB 'Q?heal' AND e.feature='heal' AND e.type='done' AND e.t BETWEEN w.t0 AND w.t1 GROUP BY m.p, spell) WHERE rk <= 3 ORDER BY p, eff DESC;
SELECT 'sentinel_heal', m.p, SUM(json_extract(e.payload,'$.effective'))
  FROM event e JOIN m ON m.guid=e.guid JOIN w ON w.p=m.p
  WHERE m.name GLOB 'Q?heal' AND e.feature='heal' AND e.type='done'
    AND e.t BETWEEN (SELECT MIN(e2.t) FROM event e2 JOIN m x ON x.guid=e2.guid AND x.p=m.p WHERE e2.feature='pull' AND e2.type='pull' AND json_extract(e2.payload,'$.entry')=244100) AND w.t1 GROUP BY m.p;
SELECT 'stuck', m.p, json_extract(e.payload,'$.classification'), COUNT(*) FROM event e JOIN m ON m.guid=e.guid JOIN w ON w.p=m.p
  WHERE e.subsystem='Group' AND e.feature='stuck' AND e.t BETWEEN w.t0 AND w.t1 GROUP BY m.p, 3;
SELECT 'wipe', m.p, e.t - w.t0, substr(e.payload,1,200) FROM event e JOIN m ON m.guid=e.guid JOIN w ON w.p=m.p
  WHERE e.subsystem='Group' AND e.feature='wipe' AND e.t BETWEEN w.t0 AND w.t1;
