-- Auto Shot (75) and melee (0) per hit with Player::CalculateMinMaxDamage at AP/3.5 (tree code) and with an
-- experimental AP/6 build (not committed). Windows (unix s): AP/3.5 Auto Shot 1796777977..1796778115, AP/3.5 Fury melee 1796778711..1796778939,
-- AP/6 all three from 1796778939. Against bots-events.sqlite of slice i1385k (archived, RAW-WINDOWS.md).
.headers on
.mode column
SELECT CASE WHEN e.t < 1796778939*1000 THEN 'AP/3.5' ELSE 'AP/6' END AS build, b.name, json_extract(e.payload,'$.spell') AS spell,
       count(*) AS hits, round(avg(json_extract(e.payload,'$.amount'))) AS avg_hit,
       min(json_extract(e.payload,'$.amount')) AS min_hit, max(json_extract(e.payload,'$.amount')) AS max_hit
FROM event e JOIN bot b ON b.guid=e.guid
WHERE e.feature='damage' AND e.type='done' AND json_extract(e.payload,'$.source') IS NULL
  AND ((b.name IN ('Daelin','Kevyn') AND json_extract(e.payload,'$.spell')=75 AND ((e.t > 1796777977*1000 AND e.t < 1796778115*1000) OR e.t > 1796778939*1000))
    OR (b.name='Hrwarr' AND json_extract(e.payload,'$.spell')=0 AND e.t > 1796778711*1000))
GROUP BY 1,2,3 ORDER BY 2,1;
