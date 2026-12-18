SELECT json_extract(payload,'$.caster') AS caster, count(*) AS hits, sum(json_extract(payload,'$.amount')) AS dmg,
       round(sum(json_extract(payload,'$.amount'))*1000.0/(:t1-:t0)) AS dps, (max(t)-min(t))/1000.0 AS active_s
FROM event WHERE feature='metrics' AND type='spellhit' AND t BETWEEN :t0 AND :t1
  AND json_extract(payload,'$.kind') IN ('dmg','periodic') AND json_extract(payload,'$.victim') LIKE '%Training Dummy%'
GROUP BY 1;
SELECT b.name, e.type, count(*) FROM event e JOIN bot b ON b.guid=e.guid WHERE e.feature='rotation' AND e.type IN ('engage','fight_end','cast','cast_verified','cast_unverified') AND e.t BETWEEN :t0 AND :t1 GROUP BY 1,2;
SELECT json_extract(payload,'$.source_entry') AS src_entry, json_extract(payload,'$.caster') AS caster, count(*) AS swings FROM event WHERE feature='damage' AND type='pet_white' AND t BETWEEN :t0 AND :t1 GROUP BY 1,2;
