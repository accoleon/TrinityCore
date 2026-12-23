-- The RestedXP guides of the Midnight introduction, all of their editions.

-- The Horde editions take "Midnight" and the summon from the image of Lady Liadrin in Orgrimmar, not the one in Stormwind.
UPDATE `bot_guide_step` SET `map_id` = 1, `area_id` = 1637, `loc_uimap` = 85, `world_x` = 1590.14, `world_y` = -4435.73
WHERE `source` = 'rxp' AND `faction` = 'Horde' AND `map_id` = 0 AND `world_x` < -8600
  AND ((`quest_id` = 91281 AND `action` IN ('accept', 'kill')) OR (`quest_id` = 88719 AND `action` = 'talk' AND `objective_index` = 1));
DELETE p FROM `bot_guide_step_point` p JOIN `bot_guide_step` s ON s.`id` = p.`step_id`
WHERE s.`source` = 'rxp' AND s.`quest_id` IN (91281, 88719) AND s.`action` IN ('kill', 'talk') AND p.`map_id` = 1;

-- Reminder rows of a turn-in, an accept or a talk that a later row of the guide does at its own place: the reminder itself
-- carries the point of the step it runs beside, where nobody takes the quest.
DELETE p FROM `bot_guide_step_point` p JOIN `bot_guide_step` s ON s.`id` = p.`step_id`
WHERE s.`source` = 'rxp' AND s.`sticky` = 1 AND s.`map_id` = 2858
  AND ((s.`action` = 'turnin' AND s.`quest_id` IN (86769, 86806)) OR (s.`action` = 'accept' AND s.`quest_id` = 86770)
    OR (s.`action` = 'talk' AND s.`quest_id` IS NULL AND s.`npc_id` IS NULL));
DELETE FROM `bot_guide_step`
WHERE `source` = 'rxp' AND `sticky` = 1 AND `map_id` = 2858
  AND ((`action` = 'turnin' AND `quest_id` IN (86769, 86806)) OR (`action` = 'accept' AND `quest_id` = 86770)
    OR (`action` = 'talk' AND `quest_id` IS NULL AND `npc_id` IS NULL));

-- The travel toys the guide offers to those who own them are no way to do the quest.
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `action` = 'use' AND `quest_id` = 86849 AND `item_id` IN (132516, 153123);
UPDATE `bot_guide_step` SET `action` = 'kill', `item_id` = NULL, `npc_id` = 240573, `bound` = 0, `complete_cond` = NULL,
  `respawn_s` = NULL, `event_trigger` = 'at_spawn', `event_trigger_id` = 99401102, `event_hold_src` = 'none', `event_end` = 'targets_attackable'
WHERE `source` = 'rxp' AND `action` = 'use' AND `quest_id` = 86805 AND `objective_index` = 2 AND `item_id` = 153123;

-- "Luminous Wings" (86806): the civilians are rescued where they stand, from the dragonhawk's back, and the ride ends at the landing.
DELETE p FROM `bot_guide_step_point` p JOIN `bot_guide_step` s ON s.`id` = p.`step_id`
WHERE s.`source` = 'rxp' AND s.`quest_id` = 86806 AND s.`objective_index` = 3;
UPDATE `bot_guide_step` SET `action` = 'objective', `npc_id` = NULL, `npc_name` = NULL, `npc_ids` = NULL, `bound` = 0, `complete_cond` = NULL,
  `respawn_s` = NULL, `world_x` = 10366.5, `world_y` = -3959.57
WHERE `source` = 'rxp' AND `action` = 'kill' AND `quest_id` = 86806 AND `objective_index` = 3;
UPDATE `bot_guide_step` SET `quest_id` = 86806, `world_x` = 10745.3, `world_y` = -4246.93
WHERE `source` = 'rxp' AND `action` = 'objective' AND `quest_id` IS NULL AND `map_id` = 2858
  AND `world_x` BETWEEN 10755.1 AND 10755.3 AND `world_y` BETWEEN -4255.6 AND -4255.5;
