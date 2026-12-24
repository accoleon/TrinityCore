-- Turn-in rows of quest 39774 per rxp guide, and the cast/talk rows of quest 42104.
SELECT guide, SUM(action = 'turnin') AS turnin_rows,
       GROUP_CONCAT(CONCAT(action, ':', step_order, ':', id) ORDER BY step_order, id SEPARATOR ' ') AS rows_of_39774
  FROM bot_guide_step WHERE source = 'rxp' AND quest_id = 39774 GROUP BY guide ORDER BY guide;
SELECT guide, id, step_order, action, npc_id, spell_id, objective_index, complete_cond, bound, respawn_s,
       (SELECT COUNT(*) FROM bot_guide_step_point p WHERE p.step_id = s.id) AS points
  FROM bot_guide_step s WHERE source = 'rxp' AND quest_id = 42104 AND (action IN ('cast', 'talk') OR spell_id = 210891)
 ORDER BY guide, step_order, id;
