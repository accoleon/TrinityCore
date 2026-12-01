-- item 1312: the bot event lines the report cites (sqlite3 -readonly stacks/active/slice-i1312/logs/worldserver/bots-events.sqlite < events.sql)
.mode list
SELECT 'kept_over_band', e.id, b.name, e.map, e.level, e.payload FROM event e JOIN bot b ON b.guid=e.guid WHERE e.subsystem='Guide' AND e.feature='cursor' AND e.type IN ('kept_over_band','resumed','dropped') AND b.name IN ('Dkovera','Negtesta') ORDER BY e.id;
SELECT 'chromie_at_609', COUNT(*) FROM event e WHERE e.map=609 AND e.payload LIKE '%chromie_time_choice%';
SELECT 'no_route_609', COUNT(*) FROM event e WHERE e.map=609 AND e.payload LIKE '%no_route%';
SELECT 'gather', b.name, json_extract(e.payload,'$.result'), COUNT(*), MAX(json_extract(e.payload,'$.have')) FROM event e JOIN bot b ON b.guid=e.guid WHERE e.payload LIKE '%owned_summon_item%' GROUP BY b.name, json_extract(e.payload,'$.result');
SELECT 'objective', e.id, b.name, e.payload FROM event e JOIN bot b ON b.guid=e.guid WHERE e.subsystem='Guide' AND e.feature='quest' AND e.type IN ('objective','turned_in','problem') AND json_extract(e.payload,'$.quest')=12698 ORDER BY e.id;
SELECT 'no_credit_12698', COUNT(*) FROM event e WHERE e.payload LIKE '%objective_no_credit%' AND json_extract(e.payload,'$.quest')=12698;
SELECT 'stop_12701', e.id, b.name, e.payload FROM event e JOIN bot b ON b.guid=e.guid WHERE e.subsystem='Guide' AND e.type IN ('failed') AND json_extract(e.payload,'$.quest_id')=12701 ORDER BY e.id;
