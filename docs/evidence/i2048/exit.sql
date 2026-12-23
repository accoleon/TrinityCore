-- Read with: sqlite3 -readonly logs/worldserver/bots-events.sqlite < exit.sql   (times UTC)
.headers on
.mode list
-- pad crossings, per bot
SELECT b.name, time(e.t/1000,'unixepoch') utc, CAST(e.x AS INT) x, CAST(e.y AS INT) y, CAST(e.z AS INT) z,
  json_extract(e.payload,'$.link') link, json_extract(e.payload,'$.result') result
FROM event e JOIN bot b USING(guid) WHERE b.name LIKE 'Exit%' AND e.feature='navlink' AND e.type='cross' ORDER BY b.name, e.t;
-- island recoveries and blocked walks
SELECT COUNT(*) island_recovery_or_walk_blocked FROM event e JOIN bot b USING(guid)
WHERE b.name LIKE 'Exit%' AND e.type IN ('island_recovery','walk_blocked');
-- the hop that opens on map 2601, the first trip's close, and quest 83139's accept
SELECT b.name, time(e.t/1000,'unixepoch') utc, e.type, e.map, CAST(e.x AS INT) x, CAST(e.y AS INT) y, CAST(e.z AS INT) z,
  json_extract(e.payload,'$.z_source') z_source, json_extract(e.payload,'$.z_used') z_used,
  json_extract(e.payload,'$.outcome') outcome, json_extract(e.payload,'$.quest') quest
FROM event e JOIN bot b USING(guid) WHERE b.name LIKE 'Exitmine%' AND
  ((e.type='hop_open' AND e.map=2601) OR (e.type='trip_close' AND json_extract(e.payload,'$.trip_no')=1)
   OR (e.type='accepted' AND json_extract(e.payload,'$.quest')=83139)) ORDER BY b.name, e.t;
-- trip closes of the other bots up to the tower exit and the portal
SELECT b.name, time(e.t/1000,'unixepoch') utc, e.map, CAST(e.x AS INT) x, CAST(e.y AS INT) y, CAST(e.z AS INT) z,
  json_extract(e.payload,'$.trip_no') trip, json_extract(e.payload,'$.outcome') outcome
FROM event e JOIN bot b USING(guid) WHERE b.name NOT LIKE 'Exitmine%' AND b.name LIKE 'Exit%' AND e.type='trip_close'
  AND json_extract(e.payload,'$.trip_no')<=2 ORDER BY b.name, e.t;
-- the Mage Quarter bot without quest 86852
SELECT b.name, time(e.t/1000,'unixepoch') utc, e.type, json_extract(e.payload,'$.found') found, json_extract(e.payload,'$.reason') reason
FROM event e JOIN bot b USING(guid) WHERE b.name='Exitmage' AND e.type IN ('planned','parked','failed');
