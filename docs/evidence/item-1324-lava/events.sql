-- Item 1324: per-bot Lava 372339 ticks, lava/self deaths, Hazard step-outs since event id :from
-- sqlite3 -readonly logs/worldserver/bots-events.sqlite -cmd ".param set :from N" < events.sql
SELECT b.name,
  SUM(e.subsystem='Combat' AND e.feature='damage' AND e.type='taken' AND json_extract(e.payload,'$.spell')=372339) AS lava_ticks,
  SUM(e.subsystem='Combat' AND e.feature='death' AND e.type='died') AS deaths_all,
  SUM(e.subsystem='Combat' AND e.feature='death' AND e.type='died' AND json_extract(e.payload,'$.cause') IN ('self','environmental')) AS deaths_lava,
  SUM(e.subsystem='Hazard' AND e.type='step_out') AS step_outs,
  SUM(e.subsystem='Hazard' AND e.type='refused') AS refused,
  SUM(e.subsystem='Guide' AND e.feature='step' AND e.type='done') AS steps_done,
  SUM(e.subsystem='Guide' AND e.feature='step' AND e.type IN ('failed','skipped')) AS steps_failed_skipped
FROM event e JOIN bot b USING(guid)
WHERE e.id > :from AND b.name IN ('Keelor','Halsey','Kevyn')
GROUP BY b.name ORDER BY b.name;
