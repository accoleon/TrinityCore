-- The crossing lane's numbers of one party run, from the bot event log (event table).
.headers on
.mode column
SELECT 'cross' AS row, json_extract(payload,'$.link') AS link, json_extract(payload,'$.kind') AS kind, json_extract(payload,'$.reason') AS asker,
       json_extract(payload,'$.result') AS result, COALESCE(json_extract(payload,'$.why'),'') AS why, COUNT(*) AS n
  FROM event WHERE subsystem='Travel' AND feature='navlink' AND type='cross' AND json_extract(payload,'$.via')='dungeon' GROUP BY 2,3,4,5,6;
SELECT 'approach' AS row, json_extract(payload,'$.link') AS link, json_extract(payload,'$.reason') AS asker,
       json_extract(payload,'$.result') AS result, COALESCE(json_extract(payload,'$.why'),'') AS why, COUNT(*) AS n
  FROM event WHERE subsystem='Travel' AND feature='navlink' AND type='approach' GROUP BY 2,3,4,5;
SELECT 'use' AS row, json_extract(payload,'$.link') AS link, COUNT(*) AS n
  FROM event WHERE subsystem='Travel' AND feature='navlink' AND type='use' GROUP BY 2;
-- Every hop has one end: started = ended, but for a member that died, left or changed instance in flight.
SELECT 'hop ends' AS row, SUM(json_extract(payload,'$.result')='hop') AS started,
       SUM(json_extract(payload,'$.result') IN ('crossed','timed_out','dropped')) AS ended
  FROM event WHERE subsystem='Travel' AND feature='navlink' AND type='cross' AND json_extract(payload,'$.via')='dungeon';
SELECT 'use_link hold' AS row, COALESCE(json_extract(payload,'$.state'), json_extract(payload,'$.result')) AS state, COUNT(*) AS n
  FROM event WHERE subsystem='Group' AND feature='lead' AND type='regroup' AND json_extract(payload,'$.hold')='use_link' GROUP BY 2;
-- The order rows (new).
SELECT 'order' AS row, json_extract(payload,'$.step') AS step, json_extract(payload,'$.state') AS state,
       COALESCE(json_extract(payload,'$.reason'),'') AS reason, COUNT(*) AS n
  FROM event WHERE subsystem='Group' AND feature='controller' AND type='order' AND json_extract(payload,'$.kind')='cross' GROUP BY 2,3,4;
