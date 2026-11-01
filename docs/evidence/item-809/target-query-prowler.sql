SELECT ct.entry, ct.name, ct.unit_class, d.ContentTuningID ct_id, d.LevelScalingDeltaMax dmax, COUNT(*) spawns, ROUND(AVG(nn.nn),1) avg_nn_yd, ROUND(MIN(nn.nn),1) min_nn_yd
FROM creature c JOIN creature_template ct ON ct.entry=c.id
JOIN creature_template_difficulty d ON d.Entry=ct.entry AND d.DifficultyID=0
JOIN (SELECT a.guid, MIN(SQRT(POW(a.position_x-b.position_x,2)+POW(a.position_y-b.position_y,2))) nn
      FROM creature a JOIN creature b ON b.map=0 AND b.guid<>a.guid AND ABS(a.position_x-b.position_x)<80 AND ABS(a.position_y-b.position_y)<80
      JOIN creature_template bt ON bt.entry=b.id AND bt.npcflag=0
      WHERE a.map=0 AND SQRT(POW(a.position_x+9363,2)+POW(a.position_y+1272,2)) < 200 GROUP BY a.guid) nn ON nn.guid=c.guid
WHERE c.map=0 AND SQRT(POW(c.position_x+9363,2)+POW(c.position_y+1272,2)) < 200 AND ct.npcflag=0
GROUP BY ct.entry ORDER BY spawns DESC;
