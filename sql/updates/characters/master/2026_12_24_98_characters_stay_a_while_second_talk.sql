-- "Stay a While" (70132): the talk with Veritistrasz whose option is 63862 credits the quest's second objective. A guide
-- that has a row of its own for that objective keeps its rows.
UPDATE `bot_guide_step` s
LEFT JOIN (SELECT DISTINCT `guide` FROM `bot_guide_step` WHERE `quest_id` = 70132 AND `action` = 'talk' AND `objective_index` = 2 AND `gossip_option_id` IS NULL) other
    ON other.`guide` = s.`guide`
SET s.`objective_index` = 2, s.`complete_cond` = 1789764549
WHERE s.`quest_id` = 70132 AND s.`action` = 'talk' AND s.`npc_id` = 194076 AND s.`gossip_option_id` = 63862
    AND s.`complete_cond` = 959969345 AND other.`guide` IS NULL;
