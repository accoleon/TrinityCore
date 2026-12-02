-- Every damage-taken row of a Discipline Priest (Qcheal) within 2 s after its own Shadow Mend 186263 on itself,
-- with the row's source amount and the median of that spell's other hits on the same bot (its normal amount).
.mode list
.separator ' | '
WITH sm AS (
  SELECT e.guid, e.t FROM event e JOIN bot b ON b.guid = e.guid
  WHERE b.name = 'Qcheal' AND e.feature = 'heal' AND e.type = 'done'
    AND json_extract(e.payload, '$.spell') = 186263 AND json_extract(e.payload, '$.target') = 'Qcheal'),
taken AS (
  SELECT e.guid, e.t, json_extract(e.payload, '$.spell') AS spell, json_extract(e.payload, '$.source') AS src,
         json_extract(e.payload, '$.kind') AS kind, json_extract(e.payload, '$.original') AS original,
         json_extract(e.payload, '$.killed') AS killed
  FROM event e JOIN bot b ON b.guid = e.guid
  WHERE b.name = 'Qcheal' AND e.feature = 'damage' AND e.type = 'taken')
SELECT 'self_shadow_mends', COUNT(*) FROM sm;
WITH sm AS (
  SELECT e.guid, e.t, json_extract(e.payload, '$.amount') AS heal FROM event e JOIN bot b ON b.guid = e.guid
  WHERE b.name = 'Qcheal' AND e.feature = 'heal' AND e.type = 'done'
    AND json_extract(e.payload, '$.spell') = 186263 AND json_extract(e.payload, '$.target') = 'Qcheal'),
taken AS (
  SELECT e.guid, e.t, json_extract(e.payload, '$.spell') AS spell, json_extract(e.payload, '$.source') AS src,
         json_extract(e.payload, '$.kind') AS kind, json_extract(e.payload, '$.original') AS original,
         json_extract(e.payload, '$.killed') AS killed
  FROM event e JOIN bot b ON b.guid = e.guid
  WHERE b.name = 'Qcheal' AND e.feature = 'damage' AND e.type = 'taken')
SELECT 'after_sm', sm.t, sm.heal, tk.t - sm.t AS dt_ms, tk.src, tk.spell, tk.kind, tk.original, tk.killed,
       (SELECT MAX(t2.original) FROM taken t2 WHERE t2.spell = tk.spell AND t2.src = tk.src
          AND NOT EXISTS (SELECT 1 FROM sm s2 WHERE t2.t BETWEEN s2.t AND s2.t + 12000)) AS max_outside_sm
FROM sm JOIN taken tk ON tk.t BETWEEN sm.t AND sm.t + 2000
ORDER BY sm.t, tk.t;
