-- Per party (members Q<letter>*): run entry, boss kills (241812 The Hoardmonger, 244100 Sentinel of Winter), wipes, deaths.
.mode list
.separator ' | '
WITH m AS (SELECT guid, name, substr(name,1,2) AS p FROM bot WHERE name GLOB 'Q[a-g]*')
SELECT m.p,
  (SELECT MIN(e.t) FROM event e JOIN m x ON x.guid=e.guid AND x.p=m.p WHERE e.feature='run' AND e.type='enter') AS entered,
  (SELECT MIN(e.t) FROM event e JOIN m x ON x.guid=e.guid AND x.p=m.p WHERE e.feature='pull' AND e.type='kill' AND json_extract(e.payload,'$.entry')=241812) AS hoard_kill,
  (SELECT MIN(e.t) FROM event e JOIN m x ON x.guid=e.guid AND x.p=m.p WHERE e.feature='pull' AND e.type='pull' AND json_extract(e.payload,'$.entry')=244100) AS sentinel_pull,
  (SELECT MIN(e.t) FROM event e JOIN m x ON x.guid=e.guid AND x.p=m.p WHERE e.feature='pull' AND e.type='kill' AND json_extract(e.payload,'$.entry')=244100) AS sentinel_kill,
  (SELECT COUNT(DISTINCT e.t/5000) FROM event e JOIN m x ON x.guid=e.guid AND x.p=m.p WHERE e.subsystem='Group' AND e.feature='wipe' AND e.type='wipe') AS wipes,
  (SELECT COUNT(*) FROM event e JOIN m x ON x.guid=e.guid AND x.p=m.p WHERE e.feature='damage' AND e.type='taken' AND json_extract(e.payload,'$.killed')=1) AS deaths,
  (SELECT COUNT(*) FROM event e JOIN m x ON x.guid=e.guid AND x.p=m.p WHERE e.feature='pull' AND e.type='kill') AS kills,
  (SELECT MAX(e.t) FROM event e JOIN m x ON x.guid=e.guid AND x.p=m.p) AS last_t
FROM m GROUP BY m.p ORDER BY m.p;
