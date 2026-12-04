-- Training Wings 70061 bot run: seat, objective credit, vehicle casts, leaving the whelp and the turn-in.
-- Run against the slice's bots-events.sqlite (archived per RAW-WINDOWS.md) with :name = the staged bot.
SELECT e.id, e.t, e.subsystem, e.feature, e.type, round(e.z) AS z, substr(e.payload, 1, 220)
FROM event e JOIN bot b ON b.guid = e.guid
WHERE b.name = :name AND e.subsystem = 'Guide'
  AND (e.type IN ('click', 'objective', 'turned_in', 'left', 'seated', 'set_down', 'leg_done') OR e.feature = 'ride')
ORDER BY e.id;

-- The whelp's spells: casts per spell, result and pass, and their damage.
SELECT json_extract(e.payload, '$.spell') AS spell, json_extract(e.payload, '$.kind') AS kind,
       json_extract(e.payload, '$.result') AS result, count(*)
FROM event e JOIN bot b ON b.guid = e.guid
WHERE b.name = :name AND e.feature = 'interact' AND e.type = 'cast'
GROUP BY 1, 2, 3;
SELECT json_extract(e.payload, '$.spell') AS spell, json_extract(e.payload, '$.target') AS target, count(*),
       sum(json_extract(e.payload, '$.killed')) AS kills
FROM event e JOIN bot b ON b.guid = e.guid
WHERE b.name = :name AND e.feature = 'damage'
GROUP BY 1, 2;
