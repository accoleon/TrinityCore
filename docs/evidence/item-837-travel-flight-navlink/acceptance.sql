-- Run: sqlite3 -readonly <stack>/logs/worldserver/bots-events.sqlite < acceptance.sql
SELECT e.feature, e.type, e.payload FROM event e JOIN bot b ON b.guid = e.guid
 WHERE b.name = 'Taxiwar' AND e.subsystem = 'Travel'
   AND e.feature IN ('flight','navlink','executor','steer') AND e.type IN ('leg','cross','hop_action','nav_link')
   AND NOT (e.feature = 'steer' AND e.type = 'leg')
 ORDER BY e.t, e.id;
