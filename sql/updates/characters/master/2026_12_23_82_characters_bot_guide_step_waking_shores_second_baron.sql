-- An imported RestedXP guide can carry the kill step of only the first of a
-- quest's two item objectives, because the addon's section completes only that
-- one; the second objective then stays open at the turn-in. Such a guide takes a
-- kill step for the second objective right after the first one's, at the same
-- step order. The added row is unbound: a bound row would join the first one's
-- group, which passes on the first objective alone. A guide that already has a
-- row for the second objective is left as it is.
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`, `arg2`, `arg3`, `op`, `negate`, `raw`)
SELECT c.* FROM (SELECT 'guide' AS `owner`, 1239508253 AS `cond_id`, 0 AS `alt`, 'objective_remaining' AS `kind`,
                        66112 AS `arg1`, 2 AS `arg2`, 0 AS `arg3`, '==' AS `op`, 0 AS `negate`, NULL AS `raw`) c
 WHERE NOT EXISTS (SELECT 1 FROM `bot_condition` b
                    WHERE b.`owner` = c.`owner` AND b.`cond_id` = c.`cond_id` AND b.`alt` = c.`alt`);

INSERT INTO `bot_guide_step`
      (`id`, `source`, `guide`, `faction`, `level_min`, `level_max`, `step_order`, `action`,
       `quest_id`, `objective_index`, `npc_id`, `npc_name`, `coord_frame`, `coord_map`, `floor`,
       `world_x`, `world_y`, `x`, `y`, `map_id`, `area_id`, `loc_source`, `loc_uimap`,
       `sticky`, `complete_cond`, `bound`, `sticky_orders`)
SELECT 900000000 + s.`id`, s.`source`, s.`guide`, s.`faction`, s.`level_min`, s.`level_max`, s.`step_order`, s.`action`,
       s.`quest_id`, 2, 192266, 'Baron Crustcore', s.`coord_frame`, '2022', s.`floor`,
       3281.3, -1320.11, 74.88, 39.31, 2444, 13644, s.`loc_source`, 2022,
       0, 1239508253, 0, s.`sticky_orders`
  FROM `bot_guide_step` s
  LEFT JOIN `bot_guide_step` o
    ON o.`source` = s.`source` AND o.`guide` = s.`guide`
   AND o.`quest_id` = s.`quest_id` AND o.`objective_index` = 2
 WHERE s.`source` = 'rxp' AND s.`action` = 'kill' AND s.`quest_id` = 66112
   AND s.`objective_index` = 1 AND s.`npc_id` = 192274 AND s.`bound` = 1
   AND o.`id` IS NULL;

UPDATE `bot_guide_step` SET `bound` = 0
 WHERE `id` >= 900000000 AND `source` = 'rxp' AND `quest_id` = 66112
   AND `objective_index` = 2 AND `npc_id` = 192266 AND `bound` = 1;
