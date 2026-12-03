-- Qgheal: Chrono Flames 431443 casts (rotation verify rows by target kind) and what Living Flame produced
-- (361500 damage, 361509 heal, Essence Burst gains) over the whole events DB given.
.mode list
.separator ' | '
SELECT 'cast_431443', e.type, CASE WHEN json_extract(e.payload,'$.target_entry') = 0 THEN 'friend' ELSE 'enemy' END, COUNT(*)
  FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='Qgheal' AND e.feature='rotation' AND json_extract(e.payload,'$.spell')=431443 GROUP BY 2, 3;
SELECT 'lf_damage_361500', COUNT(*), SUM(json_extract(e.payload,'$.amount'))
  FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='Qgheal' AND e.feature='damage' AND e.type='done' AND json_extract(e.payload,'$.spell')=361500;
SELECT 'lf_heal_361509', COUNT(*), SUM(json_extract(e.payload,'$.effective')), SUM(json_extract(e.payload,'$.overheal'))
  FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='Qgheal' AND e.feature='heal' AND e.type='done' AND json_extract(e.payload,'$.spell')=361509;
SELECT 'essence_burst_gained', json_extract(e.payload,'$.spell'), COUNT(*)
  FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='Qgheal' AND e.feature='proc' AND e.type='essence_burst' AND json_extract(e.payload,'$.what')='gained' GROUP BY 2;
