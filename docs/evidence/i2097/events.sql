-- rows of the two staged bots about the quest, the item, the mushroom and step transitions
SELECT e.id, b.name, time(e.t/1000,'unixepoch') AS utc, e.subsystem||'.'||e.feature||'.'||e.type AS ev, round(e.x,1), round(e.y,1), round(e.z,1), e.payload
FROM event e JOIN bot b ON b.guid=e.guid
WHERE b.name IN ('Mirel','Aldric')
  AND (e.payload LIKE '%508709%' OR e.payload LIKE '%238651%' OR e.payload LIKE '%86859%' OR e.payload LIKE '%no_drop_source%'
    OR e.payload LIKE '%mechanic_skip%' OR e.type IN ('problem','failed','mechanic_skip')
    OR (e.subsystem='Guide' AND e.feature IN ('step','cursor')) OR e.type IN ('walk_blocked','fly_blocked','parked'))
ORDER BY e.id;
