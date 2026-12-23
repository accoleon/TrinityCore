-- The portals out of the Sanctum of the Sages in Boralus stand in the phase that phase_area gives after "Sanctum of the Sages"
-- (47186): no other character of any level sees them.
DELETE FROM `bot_condition` WHERE `owner` = 'travel' AND `cond_id` = 3000047186;
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`) VALUES
('travel', 3000047186, 0, 'faction', 1),
('travel', 3000047186, 0, 'quest_completed', 47186);
UPDATE `bot_travel_edge` SET `gate_id` = 3000047186
WHERE `src_map` = 1643 AND `db_ref_type` = 2 AND `db_ref_id` IN (293552, 325967, 325968);

-- "Important Amani" (86719): the staff lies in the belongings that hold it, not in the ones the search counts.
UPDATE `bot_guide_step` SET `gameobject_id` = 539207
WHERE `action` = 'click' AND `quest_id` = 86719 AND `objective_index` = 5 AND `gameobject_id` = 506504;

-- The Iceberries (86911) grow on the bushes, not on the creature the guide names.
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 527117
WHERE `action` = 'talk' AND `quest_id` = 86911 AND `npc_id` = 244629;
