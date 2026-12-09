-- Run against stacks/active/i1636/logs/worldserver/bots-events.sqlite (archived copy: RAW-WINDOWS.md).
-- Arm A (AP/3.5, slice rev 12a86d627d): unix 1796780940..1796781192. Arm B (AP/6, rev c73025631b): 1796781273..1796781496.
-- Each arm: three 60 s rounds of '.bots summon <bot> 225983 1' (Dungeoneer's Training Dummy, level 80, armor 377) per bot.
-- Unbuffed = the hit's multiplier (auto_pct x phys_pct x total_pct) equals the lowest the bot's hand had in that arm,
-- i.e. only the passive spec and talent auras were up (auras column of Combat.damage.white).
.headers on
.mode column
WITH w AS (
  SELECT CASE WHEN e.t BETWEEN 1796780940000 AND 1796781192000 THEN 'AP/3.5'
              WHEN e.t BETWEEN 1796781273000 AND 1796781496000 THEN 'AP/6' END AS arm,
         b.name, json_extract(e.payload,'$.hand') AS hand, json_extract(e.payload,'$.spell') AS spell,
         json_extract(e.payload,'$.outcome') AS outcome, json_extract(e.payload,'$.original') AS amt,
         round(json_extract(e.payload,'$.auto_pct')*json_extract(e.payload,'$.phys_pct')*json_extract(e.payload,'$.total_pct'),4) AS mult,
         json_extract(e.payload,'$.auras') AS auras
  FROM event e JOIN bot b ON b.guid=e.guid WHERE e.feature='damage' AND e.type='white'),
base AS (SELECT arm, name, hand, min(mult) AS m FROM w WHERE arm IS NOT NULL GROUP BY 1,2,3),
nc AS (SELECT w.*, row_number() OVER (PARTITION BY w.arm,w.name,w.hand ORDER BY amt) AS rn, count(*) OVER (PARTITION BY w.arm,w.name,w.hand) AS n
       FROM w JOIN base USING (arm,name,hand) WHERE w.mult = base.m AND w.outcome='normal' AND w.amt > 0)
SELECT name, hand, spell, arm, n AS unbuffed_noncrit, min(amt) AS min_hit,
       max(CASE WHEN rn = (n+1)/2 THEN amt END) AS median_hit, max(amt) AS max_hit, max(mult) AS mult, max(auras) AS auras
FROM nc GROUP BY name, hand, arm ORDER BY name, hand, arm;
SELECT '== all white rows per arm (any multiplier, any outcome)' AS q;
WITH w AS (
  SELECT CASE WHEN e.t BETWEEN 1796780940000 AND 1796781192000 THEN 'AP/3.5'
              WHEN e.t BETWEEN 1796781273000 AND 1796781496000 THEN 'AP/6' END AS arm,
         b.name, json_extract(e.payload,'$.hand') AS hand, json_extract(e.payload,'$.spell') AS spell,
         json_extract(e.payload,'$.outcome') AS outcome, json_extract(e.payload,'$.original') AS amt,
         round(json_extract(e.payload,'$.auto_pct')*json_extract(e.payload,'$.phys_pct')*json_extract(e.payload,'$.total_pct'),4) AS mult,
         json_extract(e.payload,'$.auras') AS auras
  FROM event e JOIN bot b ON b.guid=e.guid WHERE e.feature='damage' AND e.type='white')
SELECT w.arm, w.name, w.hand, w.outcome, count(*) AS n, min(w.amt) AS min_hit, max(w.amt) AS max_hit FROM w WHERE arm IS NOT NULL GROUP BY 1,2,3,4 ORDER BY 2,3,1,4;
SELECT '== Retribution: Crusading Strikes 408385 (it replaces the white swing: Combat.damage.white rows are 0) and pet melee, Combat.damage.done' AS q;
SELECT CASE WHEN e.t BETWEEN 1796780940000 AND 1796781192000 THEN 'AP/3.5' ELSE 'AP/6' END AS arm, b.name,
       coalesce(json_extract(e.payload,'$.source'),'self') AS src, json_extract(e.payload,'$.spell') AS spell, count(*) AS n,
       min(json_extract(e.payload,'$.amount')) AS min_hit, max(json_extract(e.payload,'$.amount')) AS max_hit
FROM event e JOIN bot b ON b.guid=e.guid
WHERE e.feature='damage' AND e.type='done' AND ((e.t BETWEEN 1796780940000 AND 1796781192000) OR (e.t BETWEEN 1796781273000 AND 1796781496000))
  AND ((b.name='Gunnar' AND json_extract(e.payload,'$.spell')=408385) OR (json_extract(e.payload,'$.source') IS NOT NULL AND json_extract(e.payload,'$.spell')=0))
GROUP BY 1,2,3,4 ORDER BY 2,3,1;
