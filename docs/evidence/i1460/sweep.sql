-- accept/turnin rows of the guide from step_order 457 whose npc is spawned within 60 yd of the row point
-- but absent from creature_queststarter/questender for the quest, with no named entry spawned within 60 yd.
-- The row npc is the row's npc_id or the talk row npc of the same step_order.
WITH g AS (
 SELECT s.id, s.step_order, s.action, s.quest_id, s.map_id, s.world_x wx, s.world_y wy,
  COALESCE(s.npc_id,(SELECT t.npc_id FROM characters.bot_guide_step t WHERE t.guide=s.guide AND t.step_order=s.step_order AND t.npc_id IS NOT NULL ORDER BY t.id LIMIT 1)) npc
 FROM characters.bot_guide_step s
 WHERE s.guide LIKE '%Intro & The Waking Shores (Full Zone)' AND s.step_order>=457 AND s.action IN ('accept','turnin') AND s.quest_id IS NOT NULL),
r AS (
 SELECT g.*, (SELECT COUNT(*) FROM world.creature c WHERE c.id=g.npc AND c.map=g.map_id AND SQRT(POW(c.position_x-g.wx,2)+POW(c.position_y-g.wy,2))<=60) near_row,
  IF(g.action='accept',
   (SELECT COUNT(*) FROM world.creature_queststarter q WHERE q.quest=g.quest_id AND q.id=g.npc),
   (SELECT COUNT(*) FROM world.creature_questender q WHERE q.quest=g.quest_id AND q.id=g.npc)) has_row,
  IF(g.action='accept',
   (SELECT COUNT(*) FROM world.creature_queststarter q JOIN world.creature c ON c.id=q.id WHERE q.quest=g.quest_id AND c.map=g.map_id AND SQRT(POW(c.position_x-g.wx,2)+POW(c.position_y-g.wy,2))<=60),
   (SELECT COUNT(*) FROM world.creature_questender q JOIN world.creature c ON c.id=q.id WHERE q.quest=g.quest_id AND c.map=g.map_id AND SQRT(POW(c.position_x-g.wx,2)+POW(c.position_y-g.wy,2))<=60)) other_near,
  IF(g.action='accept',
   (SELECT GROUP_CONCAT(DISTINCT CONCAT(q.id,':',t.name)) FROM world.creature_queststarter q JOIN world.creature_template t ON t.entry=q.id WHERE q.quest=g.quest_id),
   (SELECT GROUP_CONCAT(DISTINCT CONCAT(q.id,':',t.name)) FROM world.creature_questender q JOIN world.creature_template t ON t.entry=q.id WHERE q.quest=g.quest_id)) listed
 FROM g)
SELECT r.step_order,r.action,r.quest_id,r.npc,(SELECT name FROM world.creature_template WHERE entry=r.npc) npc_name,r.near_row,r.listed
FROM r WHERE r.npc IS NOT NULL AND r.near_row>0 AND r.has_row=0 AND r.other_near=0 ORDER BY r.step_order,r.quest_id;
