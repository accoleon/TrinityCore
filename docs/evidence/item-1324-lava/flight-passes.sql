SELECT b.name,
  SUM(e.subsystem='Combat' AND e.feature='damage' AND e.type='taken' AND json_extract(e.payload,'$.spell')=372339) AS lava_ticks,
  SUM(e.subsystem='Combat' AND e.feature='death' AND e.type='died') AS deaths,
  SUM(e.subsystem='Hazard' AND e.type='step_out') AS step_outs,
  SUM(e.subsystem='Hazard' AND e.type='crossing') AS crossings,
  SUM(e.type='walk_blocked' AND json_extract(e.payload,'$.signal')='liquid_crossing') AS liquid_wb,
  SUM(e.feature='flight' AND e.type='leg' AND json_extract(e.payload,'$.result')='launched') AS fl_launch,
  SUM(e.feature='flight' AND e.type='leg' AND json_extract(e.payload,'$.result')='landed') AS fl_land,
  SUM(e.feature='flight' AND e.type='leg' AND json_extract(e.payload,'$.result')='refused') AS fl_ref,
  MAX(CASE WHEN e.subsystem='Guide' AND e.feature='step' AND e.type='open' THEN json_extract(e.payload,'$.zygor_step') END) AS max_zstep
FROM event e JOIN bot b USING(guid)
WHERE e.id > :from AND b.name IN ('Keelor','Halsey','Kevyn') GROUP BY b.name ORDER BY b.name;
