-- Corrections of the guide steps that tools/guide-compiler imports. They are not derived from the addons, so import-routes.sh applies
-- this file after an import; on a database without the steps it changes only its conditions. The statements apply in file order.

-- The imported RestedXP Elwynn Forest starting guides carry a point on another
-- continent for the steps around the Goldshire innkeeper: the addon gives the
-- innkeeper step a wrong point, and the point-less steps before it take that point
-- as their fallback. These rows take the innkeeper's point in Goldshire. Other
-- guides have legitimate steps at the replaced point, so the guide name is matched.
UPDATE `bot_guide_step`
   SET `map_id` = 0, `area_id` = 12, `loc_uimap` = 37, `x` = 43.77, `y` = 65.80,
       `world_x` = -9462.6, `world_y` = 16.233
 WHERE `source` = 'rxp' AND `guide` LIKE 'RestedXP %ac) Elwynn Forest 1%'
   AND `map_id` = 1 AND `loc_uimap` = 57;

-- "Prey: Venom Ambush" in the world quest guides: every zone's row names the Eversong Woods ambusher, and the Zul'Aman row
-- the Eversong Woods quest. Each row gets its own zone's quest and ambusher.
UPDATE `bot_guide_step` SET `quest_id` = 95942, `npc_id` = 263086 WHERE `source` IN ('rxp', 'zygor') AND `guide` LIKE '%The Coiled Isle World Quests' AND `quest_id` IN (95942, 96591) AND `npc_id` = 266444;
UPDATE `bot_guide_step` SET `quest_id` = 96588, `npc_id` = 265807 WHERE `source` IN ('rxp', 'zygor') AND `guide` LIKE '%Voidstorm World Quests' AND `quest_id` IN (96588, 96591) AND `npc_id` = 266444;
UPDATE `bot_guide_step` SET `quest_id` = 96589, `npc_id` = 266160 WHERE `source` IN ('rxp', 'zygor') AND `guide` LIKE '%Harandar World Quests' AND `quest_id` IN (96589, 96591) AND `npc_id` = 266444;
UPDATE `bot_guide_step` SET `quest_id` = 96590, `npc_id` = 266239 WHERE `source` IN ('rxp', 'zygor') AND `guide` LIKE '%Zul''Aman World Quests' AND `quest_id` IN (96590, 96591) AND `npc_id` = 266444;

-- The Zul'Aman row is done by its own quest's objective.
DELETE FROM `bot_condition` WHERE `owner` = 'guide' AND `cond_id` = 328591926;
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`, `arg2`, `arg3`, `op`, `negate`, `raw`)
VALUES ('guide', 328591926, 0, 'objective_remaining', 96590, 2, 0, '==', 0, NULL);
UPDATE `bot_guide_step` SET `complete_cond` = 328591926 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 96590 AND `complete_cond` = 328591925;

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

-- "Important Amani" (86719): the staff lies in the belongings that hold it, not in the ones the search counts.
UPDATE `bot_guide_step` SET `gameobject_id` = 539207
WHERE `source` IN ('rxp', 'zygor') AND `action` = 'click' AND `quest_id` = 86719 AND `objective_index` = 5 AND `gameobject_id` = 506504;

-- The Iceberries (86911) grow on the bushes, not on the creature the guide names.
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 527117
WHERE `source` IN ('rxp', 'zygor') AND `action` = 'talk' AND `quest_id` = 86911 AND `npc_id` = 244629;

-- A guide row's count on a progress bar objective is a percentage of the bar: the row is done once the bar
-- lacks at most 100 - count percent.
DELETE FROM `bot_condition` WHERE `owner` = 'guide' AND `cond_id` IN (1852965996, 1620599638, 2104970316, 1421867198, 883503057, 448904768, 9352249);
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`, `arg2`, `arg3`, `op`, `negate`, `raw`) VALUES
('guide', 1852965996, 0, 'objective_remaining', 86624, 2, 85, '<=', 0, NULL),
('guide', 1620599638, 0, 'objective_remaining', 86624, 2, 75, '<=', 0, NULL),
('guide', 2104970316, 0, 'objective_remaining', 86624, 2, 60, '<=', 0, NULL),
('guide', 1421867198, 0, 'objective_remaining', 86624, 2, 50, '<=', 0, NULL),
('guide', 883503057, 0, 'objective_remaining', 86624, 2, 35, '<=', 0, NULL),
('guide', 448904768, 0, 'objective_remaining', 86624, 2, 25, '<=', 0, NULL),
('guide', 9352249, 0, 'objective_remaining', 86624, 2, 10, '<=', 0, NULL);

-- A count of 100 keeps the full-bar condition (objective_remaining == 0).
UPDATE `bot_guide_step` SET `complete_cond` = 1852965996
WHERE `source` = 'zygor' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'click'
AND `gameobject_id` = 544143 AND `complete_cond` IN (2130744512, 1852965996);
UPDATE `bot_guide_step` SET `complete_cond` = 1620599638
WHERE `source` = 'zygor' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'click'
AND `gameobject_id` = 505577 AND `complete_cond` IN (2130744512, 1620599638);
UPDATE `bot_guide_step` SET `complete_cond` = 2104970316
WHERE `source` = 'zygor' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'click'
AND `gameobject_id` = 527094 AND `complete_cond` IN (2130744512, 2104970316);
UPDATE `bot_guide_step` SET `complete_cond` = 1421867198
WHERE `source` = 'zygor' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'click'
AND `gameobject_id` = 527099 AND `complete_cond` IN (2130744512, 1421867198);
UPDATE `bot_guide_step` SET `complete_cond` = 883503057
WHERE `source` = 'zygor' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'click'
AND `gameobject_id` = 527030 AND `complete_cond` IN (2130744512, 883503057);
UPDATE `bot_guide_step` SET `complete_cond` = 448904768
WHERE `source` = 'zygor' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'click'
AND `gameobject_id` = 544139 AND `complete_cond` IN (2130744512, 448904768);
UPDATE `bot_guide_step` SET `complete_cond` = 9352249
WHERE `source` = 'zygor' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'click'
AND `gameobject_id` = 544144 AND `complete_cond` IN (2130744512, 9352249);

-- "Stay a While" (70132): the talk with Veritistrasz whose option is 63862 credits the quest's second objective. A guide
-- that has a row of its own for that objective keeps its rows. A RestedXP row names the first objective's credit entry
-- 198729 as a kill; it becomes the talk with Veritistrasz (194076) that the option belongs to.
UPDATE `bot_guide_step` s
LEFT JOIN (SELECT DISTINCT `guide` FROM `bot_guide_step` WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 70132 AND `action` = 'talk' AND `objective_index` = 2 AND `gossip_option_id` IS NULL) other
    ON other.`guide` = s.`guide`
SET s.`action` = 'talk', s.`npc_id` = 194076, s.`objective_index` = 2, s.`complete_cond` = 1789764549
WHERE s.`quest_id` = 70132 AND s.`action` IN ('talk', 'kill') AND s.`npc_id` IN (194076, 198729) AND s.`gossip_option_id` = 63862
    AND s.`complete_cond` = 959969345 AND other.`guide` IS NULL;

-- The kill rows whose guide line writes `| q quest/objective` with a space, which the import does not read: the row belongs to
-- that quest objective.
UPDATE `bot_guide_step` s
JOIN (SELECT 213200 AS npc, 78748 AS quest, 3 AS objective UNION ALL SELECT 213195, 78748, 2 UNION ALL SELECT 226298, 83338, 1
    UNION ALL SELECT 225218, 80217, 2 UNION ALL SELECT 219801, 83181, 1 UNION ALL SELECT 222612, 83181, 2
    UNION ALL SELECT 222276, 79998, 2 UNION ALL SELECT 220362, 81672, 2 UNION ALL SELECT 215813, 79260, 2) line ON line.npc = s.`npc_id`
SET s.`quest_id` = line.quest, s.`objective_index` = line.objective
WHERE s.`source` = 'zygor' AND s.`action` = 'kill' AND s.`quest_id` IS NULL AND s.`guide` LIKE 'Leveling Guides%';

-- "Under Lock and Key" (65782): the second objective counts the use of Ayasanth's Worldbreaker Cell (375887) at the row's
-- point; its credit entry 185628 is the freed Ayasanth, a friend who stands elsewhere.
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 375887, `npc_id` = NULL, `npc_name` = NULL
WHERE `source` = 'rxp' AND `quest_id` = 65782 AND `objective_index` = 2 AND `action` = 'kill' AND `npc_id` = 185628;

-- "Cenarius, Keeper of the Grove" (40122): the reminder row in Bel'ameth takes the point of the portal beside it, where nobody gives the
-- quest; the guide's own accept row is the one in Val'sharah two steps later.
DELETE p FROM `bot_guide_step_point` p JOIN `bot_guide_step` s ON s.`id` = p.`step_id`
JOIN `bot_guide_step` own ON own.`source` = s.`source` AND own.`guide` = s.`guide` AND own.`action` = 'accept' AND own.`quest_id` = 40122 AND own.`step_order` = 3
WHERE s.`source` = 'rxp' AND s.`action` = 'accept' AND s.`quest_id` = 40122 AND s.`step_order` = 1;
DELETE s FROM `bot_guide_step` s
JOIN `bot_guide_step` own ON own.`source` = s.`source` AND own.`guide` = s.`guide` AND own.`action` = 'accept' AND own.`quest_id` = 40122 AND own.`step_order` = 3
WHERE s.`source` = 'rxp' AND s.`action` = 'accept' AND s.`quest_id` = 40122 AND s.`step_order` = 1;

-- "Skyriding Talents and You" (68798): the talk with Celormu (193411) is the third objective; the row for the skill of an older
-- build is gone.
DELETE FROM `bot_guide_step` WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 68798 AND `action` = 'talk' AND `objective_index` = 3 AND `npc_id` = 193364;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 193411, `objective_index` = 3, `complete_cond` = 319167198
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 68798 AND ((`action` = 'kill' AND `objective_index` = 3) OR (`action` = 'talk' AND `objective_index` IN (4, 5)));

-- The rows of quest objectives the current client data no longer has, and the number of the ones left.
DELETE FROM `bot_guide_step` WHERE `source` IN ('rxp', 'zygor') AND ((`quest_id` = 38907 AND `action` = 'kill' AND `npc_id` = 96813)
    OR (`quest_id` = 40593 AND `action` = 'click' AND `objective_index` = 4)
    OR (`quest_id` = 45079 AND `action` = 'kill' AND `npc_id` = 116035)
    OR (`quest_id` = 59873 AND `action` = 'collect' AND `objective_index` = 3)
    OR (`quest_id` = 66112 AND `action` IN ('collect', 'kill') AND `objective_index` = 2)
    OR (`quest_id` = 66684 AND `action` = 'kill' AND `npc_id` = 193482)
    OR (`quest_id` = 74521 AND `action` = 'talk' AND `objective_index` = 2)
    OR (`quest_id` = 75643 AND `action` = 'talk' AND `npc_id` IN (204254, 202468))
    OR (`quest_id` = 77283 AND `action` = 'talk' AND `npc_id` IN (208143, 211328))
    OR (`quest_id` IN (91026, 91030, 91031) AND `action` IN ('collect', 'kill') AND `objective_index` = 1));
UPDATE `bot_guide_step` SET `objective_index` = 1 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` IN (91026, 91030, 91031) AND `action` = 'objective' AND `objective_index` = 2;
UPDATE `bot_guide_step` SET `objective_index` = 1 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 38907 AND `action` = 'kill' AND `npc_id` = 106244;
UPDATE `bot_guide_step` SET `objective_index` = 1 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 45079 AND `action` = 'kill' AND `npc_id` = 122490;
UPDATE `bot_guide_step` SET `objective_index` = 2 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 45079 AND `action` = 'kill' AND `npc_id` = 122491;
UPDATE `bot_guide_step` SET `objective_index` = 1, `complete_cond` = 771731218
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 75643 AND `action` = 'talk' AND `npc_id` = 202467;

-- "Demon Detainment": a RestedXP guide that includes the Mucksnout Den steps only up to the label of the Ezerak step takes the
-- quest and kills the three demons, and has no row to turn it in. Each such guide gets one after its Ezerak kill row, at the
-- point of its own accept row, where the quest's ender stands. The row's id is its Ezerak row's id plus 900000000, above the
-- imported ids and below the native guides' range.
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `action` = 'turnin' AND `quest_id` = 39774 AND `id` BETWEEN 900000000 AND 999999999;
INSERT INTO `bot_guide_step` (`id`, `source`, `guide`, `faction`, `level_min`, `level_max`, `step_order`, `action`, `quest_id`,
    `npc_name`, `coord_frame`, `coord_map`, `instance_map`, `floor`, `world_x`, `world_y`, `x`, `y`, `map_id`, `area_id`,
    `loc_source`, `loc_uimap`)
SELECT 900000000 + ez.`id`, a.`source`, a.`guide`, a.`faction`, a.`level_min`, a.`level_max`, ez.`step_order`, 'turnin', a.`quest_id`,
    a.`npc_name`, a.`coord_frame`, a.`coord_map`, a.`instance_map`, a.`floor`, a.`world_x`, a.`world_y`, a.`x`, a.`y`, a.`map_id`,
    a.`area_id`, a.`loc_source`, a.`loc_uimap`
FROM `bot_guide_step` a
JOIN `bot_guide_step` ez ON ez.`source` = a.`source` AND ez.`guide` = a.`guide` AND ez.`action` = 'kill' AND ez.`quest_id` = a.`quest_id`
    AND ez.`npc_id` = 97181
WHERE a.`source` = 'rxp' AND a.`action` = 'accept' AND a.`quest_id` = 39774
    AND NOT EXISTS (SELECT 1 FROM `bot_guide_step` t WHERE t.`source` = a.`source` AND t.`guide` = a.`guide`
        AND t.`action` = 'turnin' AND t.`quest_id` = a.`quest_id`);

-- "The Underking Comes": the cast row names the horn's extra action button spell, which a bot does not know. The objective
-- counts gossip hellos with Rivermane Tauren, whose script gives the credit, so the row is a talk with them.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 100520, `spell_id` = NULL
WHERE `source` = 'rxp' AND `action` = 'cast' AND `quest_id` = 42104 AND `spell_id` = 210891;

DELETE p FROM `bot_guide_step_point` p LEFT JOIN `bot_guide_step` s ON s.`id` = p.`step_id` WHERE s.`id` IS NULL;

-- The RestedXP rows of the talk with Flight Master Doecha carry the point of the slope that leads down to her, over which the ground a
-- walk can end on lies 25 yd higher. They take the place she stands at.
UPDATE `bot_guide_step` SET `map_id` = 2694, `area_id` = 15355, `loc_uimap` = 2413, `x` = 54.20, `y` = 53.23, `world_x` = -160.03, `world_y` = -517.88
WHERE `source` = 'rxp' AND `quest_id` = 86864 AND `action` = 'kill' AND `npc_id` = 255056;

-- "The Sunwalker Path" (86845): the Faol who opens the portal is the one in the Court of the Phoenix, the guide's item there is a mount and
-- not the way through the portal, and Sunwalker Dezco stands on the Eastern Kingdoms map.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 251355 WHERE `source` = 'rxp' AND `action` = 'kill' AND `quest_id` = 86845 AND `objective_index` = 1 AND `npc_id` IN (237511, 251355);
UPDATE `bot_guide_step` SET `action` = 'kill', `item_id` = NULL, `npc_id` = 248052, `bound` = 0, `complete_cond` = NULL
WHERE `source` = 'rxp' AND `action` = 'use' AND `quest_id` = 86845 AND `objective_index` = 2 AND `item_id` = 257240;
UPDATE `bot_guide_step` SET `map_id` = 0, `loc_uimap` = 14
WHERE `source` IN ('rxp', 'zygor') AND `map_id` = 2796 AND `world_x` BETWEEN -1015.5 AND -1015.2 AND `world_y` BETWEEN -3524 AND -3523.2;

-- "The Stroke of Storms": the RestedXP rows of the way into and out of the painting name the credit; the guide clicks the
-- Ancient Visionstone.
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 542334, `npc_id` = NULL, `npc_name` = NULL
WHERE `source` = 'rxp' AND `quest_id` = 92695 AND `action` = 'kill' AND `npc_id` = 255172;

-- "To the Dragon Isles!" (65444): two of the guides' points of the crossing lie on the zeppelin's deck in the air. Every row of it
-- gets the credit and the point of the RestedXP rows at the portal beside the zeppelin on the tower.
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = 184805, `x` = 55.77, `y` = 12.63, `world_x` = 1363.12, `world_y` = -4911.34
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 65444 AND `action` IN ('kill', 'objective') AND `objective_index` = 1 AND `map_id` = 1;

-- "Adventuring in the Dragon Isles" (72293) is offered only after "Moving On" (66221). The Horde introduction and the two Waking Shores
-- editions list it and the zone choices behind it for every character; the rows apply to one that has 66221.
DELETE FROM `bot_condition` WHERE `owner` = 'guide' AND `cond_id` = 328591930;
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`, `arg2`, `arg3`, `op`, `negate`, `raw`)
VALUES ('guide', 328591930, 0, 'quest_completed', 66221, NULL, NULL, NULL, 0, NULL);
UPDATE `bot_guide_step` SET `only_cond` = 328591930
WHERE `source` = 'rxp' AND `quest_id` IN (72266, 72267, 72268, 72269, 72293) AND (`only_cond` IS NULL OR `only_cond` = 328591930)
  AND (`guide` LIKE '%DF Horde Intro Midnight%' OR `guide` LIKE '%A1The Waking Shores Multibox' OR `guide` LIKE '%A1The Waking Shores ToF');

-- "Aspectral Invitation" (65437) and "Whispers on the Winds" (65439): the RestedXP rows of the talk name the credit; the guide talks to
-- Ebyssian and to Archmage Khadgar.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 190239 WHERE `source` = 'rxp' AND `quest_id` = 65437 AND `action` = 'kill' AND `npc_id` = 184790;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 193450, `npc_name` = 'Archmage Khadgar' WHERE `source` = 'rxp' AND `quest_id` = 65439 AND `action` = 'kill' AND `npc_id` = 193469;
