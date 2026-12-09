-- Run against stacks/active/i1385i/logs/worldserver/bots-events.sqlite (archived copy: see RAW-WINDOWS.md).
-- :t0 is the staged pass start (unix s) = 1796776019.
.headers on
.mode column
SELECT '== damage per spell (pet rows carry the pet as source)' AS q;
SELECT b.name, coalesce(json_extract(e.payload,'$.source'),'self') AS src, json_extract(e.payload,'$.spell') AS spell,
       count(*) AS hits, round(avg(json_extract(e.payload,'$.amount'))) AS avg_hit, sum(json_extract(e.payload,'$.amount')) AS total
FROM event e JOIN bot b ON b.guid=e.guid
WHERE e.t > 1796776019*1000 AND e.feature='damage' AND e.type='done'
  AND json_extract(e.payload,'$.spell') IN (83381,259277,1264355,1266081,117418,184707,184709,201363,201364,1299944,96103,85384,335098,335100,193455)
GROUP BY 1,2,3 ORDER BY 1,3;
SELECT '== casts of the fixed spells' AS q;
SELECT b.name, e.type, json_extract(e.payload,'$.spell') AS spell, count(*) AS n
FROM event e JOIN bot b ON b.guid=e.guid
WHERE e.t > 1796776019*1000 AND e.type IN ('cast','cast_verified','cast_unverified','cast_refused')
  AND json_extract(e.payload,'$.spell') IN (288613,1250646,1264949,34026,259489,1264359,113656,184367,85288,335097,355913,360995,364343)
GROUP BY 1,2,3 ORDER BY 1,3,2;
SELECT '== refusals SPELL_FAILED_EQUIPPED_ITEM_CLASS this pass' AS q;
SELECT count(*) AS n FROM event e WHERE e.t > 1796776019*1000 AND e.type='cast_refused' AND e.payload LIKE '%EQUIPPED_ITEM_CLASS%';
SELECT '== Moonlight Chakram: Takedown/Trueshot, 1264949 and each 1266081 hit' AS q;
SELECT b.name, (e.t%1000000)/1000.0 AS t_s, e.type, json_extract(e.payload,'$.spell') AS spell, json_extract(e.payload,'$.target_guid') AS target, json_extract(e.payload,'$.amount') AS amount
FROM event e JOIN bot b ON b.guid=e.guid
WHERE e.t > 1796776019*1000 AND b.name IN ('Wghunt','Daelin')
  AND json_extract(e.payload,'$.spell') IN (288613,1250646,1264949,1266081) ORDER BY e.t;
SELECT '== Fists of Fury: each channel and its 117418 hits' AS q;
SELECT (e.t%1000000)/1000.0 AS t_s, e.type, json_extract(e.payload,'$.spell') AS spell, json_extract(e.payload,'$.amount') AS amount
FROM event e JOIN bot b ON b.guid=e.guid
WHERE e.t > 1796776019*1000 AND b.name='Anders' AND (json_extract(e.payload,'$.spell') IN (113656,117418)) AND e.type IN ('cast_verified','done') ORDER BY e.t;
SELECT '== pet attack power read at each Kill Command (pet_ap vs owner_rap)' AS q;
SELECT b.name, json_extract(e.payload,'$.spell') AS spell, json_extract(e.payload,'$.pet_spell') AS pet_spell, json_extract(e.payload,'$.pet_ap') AS pet_ap, json_extract(e.payload,'$.owner_rap') AS owner_rap, count(*) AS n
FROM event e JOIN bot b ON b.guid=e.guid WHERE e.t > 1796776019*1000 AND e.feature='pet' AND e.type='command' GROUP BY 1,2,3,4,5;
SELECT '== Zenet Essence Burst 369299: gained (Living Flame / Reversion trigger), Verdant Embrace (4pc) and consumed' AS q;
SELECT (e.t%1000000)/1000.0 AS t_s, e.type, json_extract(e.payload,'$.spell') AS spell, json_extract(e.payload,'$.what') AS what, json_extract(e.payload,'$.triggered_aura') AS aura
FROM event e JOIN bot b ON b.guid=e.guid
WHERE e.t > 1796776019*1000 AND b.name='Zenet' AND (e.feature='proc' OR (e.type='cast_verified' AND json_extract(e.payload,'$.spell') IN (355913,360995,364343))) ORDER BY e.t;
