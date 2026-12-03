-- Every damage-taken row of the Discipline Priest Qcheal within 2 s after its own Shadow Mend 186263 on itself,
-- with the largest hit of the same source and spell on Qcheal outside any 12 s Shadow Mend window (its normal amount).
.mode list
.separator ' | '
CREATE TEMP TABLE sm AS SELECT e.t, json_extract(e.payload,'$.amount') AS heal FROM event e
  WHERE e.guid = (SELECT guid FROM bot WHERE name='Qcheal') AND e.feature='heal' AND e.type='done'
    AND json_extract(e.payload,'$.spell')=186263 AND json_extract(e.payload,'$.target')='Qcheal';
CREATE TEMP TABLE tk AS SELECT e.t, json_extract(e.payload,'$.spell') AS spell, json_extract(e.payload,'$.source') AS src,
    json_extract(e.payload,'$.kind') AS kind, json_extract(e.payload,'$.original') AS original, json_extract(e.payload,'$.killed') AS killed
  FROM event e WHERE e.guid = (SELECT guid FROM bot WHERE name='Qcheal') AND e.feature='damage' AND e.type='taken';
SELECT 'self_shadow_mends', COUNT(*) FROM sm;
SELECT 'qcheal_taken_rows', COUNT(*), MAX(original) FROM tk;
SELECT 'after_sm', sm.t, sm.heal, tk.t - sm.t, tk.src, tk.spell, tk.kind, tk.original, tk.killed,
  (SELECT MAX(t2.original) FROM tk t2 WHERE t2.spell=tk.spell AND t2.src=tk.src
     AND NOT EXISTS (SELECT 1 FROM sm s2 WHERE t2.t BETWEEN s2.t AND s2.t+12000)) AS max_outside_sm
FROM sm JOIN tk ON tk.t BETWEEN sm.t AND sm.t+2000 ORDER BY sm.t, tk.t;
