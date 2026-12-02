-- The Dungeon.shelter rows of a run, in time order (sqlite3 bots-events.sqlite < shelter-rows.sql).
SELECT t, guid, type, round(x,1), round(y,1), payload FROM event
WHERE subsystem = 'Dungeon' AND feature = 'shelter' ORDER BY t;
