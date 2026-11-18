-- Item 1063: the windows EVIDENCE.md quotes, from the slice's bots-events.sqlite (RAW-WINDOWS.md).
-- sqlite3 -readonly bots-events.sqlite < windows.sql
.mode list
.separator ' | '
-- every cancelled leg
SELECT id, strftime('%H:%M:%f', t/1000.0,'unixepoch'), guid, payload FROM event
 WHERE subsystem='Travel' AND feature='flight' AND type='leg' AND json_extract(payload,'$.result')='cancelled';
-- the A / C windows: flight, cursor, step open/done, trip, fall, hop_failed rows of Halsey (guid of bot.name)
SELECT e.id, strftime('%H:%M:%f', e.t/1000.0,'unixepoch'), e.subsystem||'.'||e.feature||'.'||e.type,
       round(e.x,1), round(e.y,1), round(e.z,1), substr(e.payload,1,300)
  FROM event e JOIN bot b ON b.guid=e.guid
 WHERE b.name='Halsey' AND (e.id BETWEEN 3287 AND 3341 OR e.id BETWEEN 3525 AND 3682 OR e.id BETWEEN 3955 AND 4041 OR e.id BETWEEN 4894 AND 4992)
   AND (e.feature IN ('flight','cursor') OR e.type IN ('open','done','trip_open','trip_close','fall','hop_failed','watchdog'))
   AND e.feature <> 'walk_line'
 ORDER BY e.id;
-- result counts
SELECT json_extract(payload,'$.result'), count(*) FROM event WHERE subsystem='Travel' AND feature='flight' AND type='leg' GROUP BY 1;
SELECT count(*) AS hop_failed FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='Halsey' AND e.type='hop_failed';
