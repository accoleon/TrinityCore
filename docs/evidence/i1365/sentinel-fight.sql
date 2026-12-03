-- Per party: Sentinel of Winter 244100 fight window (first pull to first kill), its length, the healer's effective
-- healing and healing per second in it, and the healer's rotation casts and heal spells in it.
.mode list
.separator ' | '
CREATE TEMP TABLE m AS SELECT guid, name, substr(name,1,2) AS p FROM bot WHERE name GLOB 'Q[a-g]*';
CREATE TEMP TABLE f AS SELECT m.p,
  (SELECT MIN(e.t) FROM event e JOIN m x ON x.guid=e.guid AND x.p=m.p WHERE e.feature='pull' AND e.type='pull' AND json_extract(e.payload,'$.entry')=244100) AS t0,
  (SELECT MIN(e.t) FROM event e JOIN m x ON x.guid=e.guid AND x.p=m.p WHERE e.feature='pull' AND e.type='kill' AND json_extract(e.payload,'$.entry')=244100) AS t1
  FROM m GROUP BY m.p;
SELECT 'fight', f.p, (f.t1 - f.t0) / 1000.0 AS secs,
  (SELECT SUM(json_extract(e.payload,'$.effective')) FROM event e JOIN m ON m.guid=e.guid WHERE m.p=f.p AND m.name GLOB 'Q?heal' AND e.feature='heal' AND e.type='done' AND e.t BETWEEN f.t0 AND f.t1) AS heal,
  (SELECT SUM(json_extract(e.payload,'$.overheal')) FROM event e JOIN m ON m.guid=e.guid WHERE m.p=f.p AND m.name GLOB 'Q?heal' AND e.feature='heal' AND e.type='done' AND e.t BETWEEN f.t0 AND f.t1) AS overheal,
  CAST((SELECT SUM(json_extract(e.payload,'$.effective')) FROM event e JOIN m ON m.guid=e.guid WHERE m.p=f.p AND m.name GLOB 'Q?heal' AND e.feature='heal' AND e.type='done' AND e.t BETWEEN f.t0 AND f.t1) * 1000 / NULLIF(f.t1 - f.t0, 0) AS INTEGER) AS hps,
  (SELECT SUM(json_extract(e.payload,'$.health_removed')) FROM event e JOIN m ON m.guid=e.guid WHERE m.p=f.p AND e.feature='damage' AND e.type='taken' AND e.t BETWEEN f.t0 AND f.t1) AS party_taken
  FROM f WHERE f.t1 IS NOT NULL ORDER BY f.p;
SELECT 'fight_heal_spell', m.p, json_extract(e.payload,'$.spell'), COUNT(*), SUM(json_extract(e.payload,'$.effective')), SUM(json_extract(e.payload,'$.overheal'))
  FROM event e JOIN m ON m.guid=e.guid JOIN f ON f.p=m.p
  WHERE m.name GLOB 'Q?heal' AND e.feature='heal' AND e.type='done' AND e.t BETWEEN f.t0 AND f.t1
  GROUP BY m.p, 3 ORDER BY m.p, 5 DESC;
SELECT 'fight_cast', m.p, json_extract(e.payload,'$.spell'), COUNT(*)
  FROM event e JOIN m ON m.guid=e.guid JOIN f ON f.p=m.p
  WHERE m.name GLOB 'Q?heal' AND e.feature='rotation' AND e.type='cast' AND e.t BETWEEN f.t0 AND f.t1
  GROUP BY m.p, 3 ORDER BY m.p, 4 DESC;
SELECT 'fight_death', m.p, m.name, (e.t - f.t0) / 1000.0, json_extract(e.payload,'$.source'), json_extract(e.payload,'$.spell'), json_extract(e.payload,'$.original')
  FROM event e JOIN m ON m.guid=e.guid JOIN f ON f.p=m.p
  WHERE e.feature='damage' AND e.type='taken' AND json_extract(e.payload,'$.killed')=1 AND e.t BETWEEN f.t0 AND COALESCE(f.t1, f.t0 + 600000)
  ORDER BY m.p, e.t;
