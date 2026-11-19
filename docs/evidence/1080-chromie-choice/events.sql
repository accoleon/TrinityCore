-- Item 1080 acceptance rows from the slice's logs/worldserver/bots-events.sqlite (runs 4-5: this run's two builds).
-- Bots: Zora (guid 67, F), Zore (guid 70, D), Zorf (guid 71, E).
.headers on
.separator ' | '
SELECT b.name,
 sum(e.feature='selection' AND e.type='selected' AND e.payload LIKE '%"via":"chromie_time_choice"%') AS chromie_choice,
 sum(e.feature='interact' AND e.type='gossip' AND e.payload LIKE '%"kind":"chromie_time"%' AND e.payload LIKE '%"result":"picked"%' AND e.payload LIKE '%"gossip_option_id":51901%') AS picked_51901,
 sum(e.feature='selection' AND e.type='chromie' AND e.payload LIKE '%"what":"selection_spell"%' AND e.payload LIKE '%"record":16%') AS spell_16,
 sum(e.feature='selection' AND e.type='chromie' AND e.payload LIKE '%"what":"chosen"%') AS chosen,
 sum(e.feature='selection' AND e.type='chromie' AND e.payload LIKE '%"what":"choice_refused"%') AS choice_refused,
 sum(e.feature='selection' AND e.type='chromie' AND e.payload LIKE '%"what":"entered"%') AS entered,
 sum(e.feature='step' AND e.type='jump' AND e.payload LIKE '%"label":"Dragonflight"%') AS df_jump,
 sum(e.run_id=5 AND e.feature='selection' AND e.type='selected' AND e.payload LIKE '%"via":"next_guide"%' AND e.payload LIKE '%Dragonflight%') AS df_next_run5
FROM event e JOIN bot b ON b.guid=e.guid WHERE e.run_id>=4 AND b.name IN ('Zore','Zorf','Zora') GROUP BY b.name;
SELECT e.id, e.run_id, time(e.t/1000,'unixepoch') AS utc, b.name, e.feature, e.type, e.payload
FROM event e JOIN bot b ON b.guid=e.guid
WHERE e.run_id>=4 AND b.name IN ('Zore','Zorf','Zora') AND e.subsystem='Guide'
  AND ((e.feature='selection' AND e.type IN ('selected','chromie','chromie_time') AND e.payload NOT LIKE '%Human Starter%')
    OR (e.feature='selection' AND e.type='refused' AND e.payload LIKE '%Elwynn%')
    OR (e.feature='cursor' AND e.type IN ('dropped','staged'))
    OR (e.feature='interact' AND e.payload LIKE '%chromie_time%')
    OR (e.feature='step' AND e.type='jump'))
ORDER BY e.id;
