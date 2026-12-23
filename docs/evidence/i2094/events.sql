-- bot events up to each bot's own turn-in of 86851 (times UTC)
.mode list
SELECT e.id, time(e.t/1000,'unixepoch'), b.name, e.type, e.payload FROM event e JOIN bot b USING(guid)
 WHERE b.name IN ('Mirel','Aldric') AND json_extract(e.payload,'$.quest') = 86851 ORDER BY e.id;
.print --- fight_end: bot|entry|kills
WITH ti AS (SELECT guid, id FROM event WHERE type='turned_in' AND json_extract(payload,'$.quest')=86851)
SELECT b.name, json_extract(e.payload,'$.entry'), SUM(json_extract(e.payload,'$.kills')) FROM event e
 JOIN ti ON ti.guid=e.guid AND e.id<=ti.id JOIN bot b ON b.guid=e.guid WHERE e.type='fight_end' GROUP BY 1,2;
.print --- looted corpses: bot|entry|corpses
WITH ti AS (SELECT guid, id FROM event WHERE type='turned_in' AND json_extract(payload,'$.quest')=86851)
SELECT b.name, json_extract(e.payload,'$.entry'), COUNT(*) FROM event e
 JOIN ti ON ti.guid=e.guid AND e.id<=ti.id JOIN bot b ON b.guid=e.guid WHERE e.type='looted' GROUP BY 1,2;
.print --- mechanic_skip / problem / failed rows up to the turn-in
WITH ti AS (SELECT guid, id FROM event WHERE type='turned_in' AND json_extract(payload,'$.quest')=86851)
SELECT COUNT(*) FROM event e JOIN ti ON ti.guid=e.guid AND e.id<=ti.id
 WHERE e.type IN ('mechanic_skip','problem','failed','step_timeout');
.print --- death events
SELECT COUNT(*) FROM event WHERE feature='death' AND type<>'environmental';
