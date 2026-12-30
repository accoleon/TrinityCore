-- Corrections of the guide steps that tools/guide-compiler imports. They are not derived from the addons, so import-routes.sh applies
-- this file after an import; on a database without the steps it changes only its conditions. The statements apply in file order.

-- The imported RestedXP Elwynn Forest starting guides carry a point on another
-- continent for the steps around the Goldshire innkeeper: the addon gives the
-- innkeeper step a wrong point, and the point-less steps before it take that point
-- as their fallback. These rows take the innkeeper's point in Goldshire. Other
-- guides have legitimate steps at the replaced point, so the guide name is matched.
UPDATE `bot_guide_step`
   SET `map_id` = 0, `area_id` = 12, `loc_uimap` = 37, `x` = 43.77, `y` = 65.80,
       `world_z` = NULL, `world_x` = -9462.6, `world_y` = 16.233
 WHERE `source` = 'rxp' AND `guide` LIKE 'RestedXP %ac) Elwynn Forest 1%'
   AND `map_id` = 1 AND `loc_uimap` = 57;

-- "Regularly Scheduled Maintenance" lists its start item last, so the addons' first two indexes are the Crimson Charmer (224098) and
-- the Amber Bloom (224099), the quest's second and third objective here. The RestedXP rows are told apart by the start item's row.
UPDATE `bot_guide_step` s JOIN (SELECT DISTINCT `guide` FROM `bot_guide_step` WHERE `source` = 'rxp' AND `quest_id` = 82478 AND `item_id` = 224193) g
    ON g.`guide` = s.`guide`
   SET s.`objective_index` = IF(s.`item_id` = 224193, 2, 3), s.`item_id` = IF(s.`item_id` = 224193, 224098, 224099)
 WHERE s.`source` = 'rxp' AND s.`quest_id` = 82478 AND s.`action` = 'collect' AND s.`item_id` IN (224193, 224098);
UPDATE `bot_guide_step` SET `objective_index` = 2 WHERE `source` = 'zygor' AND `quest_id` = 82478 AND `item_id` = 224098;
UPDATE `bot_guide_step` SET `objective_index` = 3 WHERE `source` = 'zygor' AND `quest_id` = 82478 AND (`item_id` = 224099 OR `gameobject_id` = 446363);

-- "A Seeming Respite": the innkeeper of the Weaver's Lair gives the third objective, on the floor below the one the row's point resolves to.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 207476, `npc_name` = 'Kex', `bound` = 1 WHERE `source` = 'zygor' AND `quest_id` = 78393 AND `objective_index` = 3;

-- The owners of Time Lost's mementos take them on the spot: the guide accepts these quests and never turns them in, so each accept
-- row gets a turn-in row behind it. The ids are the accept row's plus 900000000.
DELETE FROM `bot_guide_step` WHERE `source` = 'zygor' AND `quest_id` IN (80679, 80680, 80681) AND `id` BETWEEN 900000000 AND 999999999;
INSERT INTO `bot_guide_step` (`id`, `source`, `guide`, `faction`, `level_min`, `level_max`, `step_order`, `action`, `quest_id`,
    `coord_frame`, `coord_map`, `floor`, `world_x`, `world_y`, `x`, `y`, `map_id`, `area_id`, `loc_source`, `loc_uimap`, `only_cond`)
SELECT 900000000 + a.`id`, a.`source`, a.`guide`, a.`faction`, a.`level_min`, a.`level_max`, a.`step_order`, 'turnin', a.`quest_id`,
    a.`coord_frame`, a.`coord_map`, a.`floor`, a.`world_x`, a.`world_y`, a.`x`, a.`y`, a.`map_id`, a.`area_id`, a.`loc_source`, a.`loc_uimap`, a.`only_cond`
FROM `bot_guide_step` a
WHERE a.`source` = 'zygor' AND a.`quest_id` IN (80679, 80680, 80681) AND a.`action` = 'accept';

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
UPDATE `bot_guide_step` SET `map_id` = 1, `area_id` = 1637, `loc_uimap` = 85, `world_z` = NULL, `world_x` = 1590.14, `world_y` = -4435.73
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
  `respawn_s` = NULL, `world_z` = NULL, `world_x` = 10366.5, `world_y` = -3959.57
WHERE `source` = 'rxp' AND `action` = 'kill' AND `quest_id` = 86806 AND `objective_index` = 3;
UPDATE `bot_guide_step` SET `quest_id` = 86806, `world_z` = NULL, `world_x` = 10745.3, `world_y` = -4246.93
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

-- "Battle Worms": the RestedXP Midnight guides name Naxa and Xist, and have no row for Arxas; the copies that are part of a longer guide
-- have no turn-in either. Each guide gets the Arxas kill row after its Xist rows and the turn-in at Mayla Highmountain. The kill
-- row is not bound: bound rows of one step are one group, done with its first objective. The ids are the Xist kill row's and the
-- one after it, plus 900000000.
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `quest_id` = 39776 AND `id` BETWEEN 900000000 AND 999999999;
INSERT INTO `bot_guide_step` (`id`, `source`, `guide`, `faction`, `level_min`, `level_max`, `step_order`, `action`, `quest_id`,
    `objective_index`, `npc_id`, `npc_name`, `coord_frame`, `coord_map`, `instance_map`, `floor`, `world_x`, `world_y`, `x`, `y`,
    `map_id`, `area_id`, `loc_source`, `loc_uimap`)
SELECT 900000000 + xi.`id`, xi.`source`, xi.`guide`, xi.`faction`, xi.`level_min`, xi.`level_max`, xi.`step_order`, 'kill', xi.`quest_id`,
    2, 99216, 'Arxas', xi.`coord_frame`, xi.`coord_map`, xi.`instance_map`, xi.`floor`, 4182.12, 3826.79, 54.63, 59, xi.`map_id`, xi.`area_id`,
    xi.`loc_source`, xi.`loc_uimap`
FROM `bot_guide_step` xi
WHERE xi.`source` = 'rxp' AND xi.`quest_id` = 39776 AND xi.`objective_index` = 3 AND xi.`action` = 'kill' AND xi.`npc_id` = 97013
    AND NOT EXISTS (SELECT 1 FROM `bot_guide_step` t WHERE t.`source` = xi.`source` AND t.`guide` = xi.`guide`
        AND t.`quest_id` = xi.`quest_id` AND t.`objective_index` = 2);
INSERT INTO `bot_guide_step` (`id`, `source`, `guide`, `faction`, `level_min`, `level_max`, `step_order`, `action`, `quest_id`,
    `npc_name`, `coord_frame`, `coord_map`, `instance_map`, `floor`, `world_x`, `world_y`, `x`, `y`, `map_id`, `area_id`,
    `loc_source`, `loc_uimap`)
SELECT 900000001 + xi.`id`, xi.`source`, xi.`guide`, xi.`faction`, xi.`level_min`, xi.`level_max`, xi.`step_order`, 'turnin', xi.`quest_id`,
    'Battle Worms', xi.`coord_frame`, xi.`coord_map`, xi.`instance_map`, xi.`floor`, 3944.18, 3922.59, 53.28, 64.05, xi.`map_id`, xi.`area_id`,
    xi.`loc_source`, xi.`loc_uimap`
FROM `bot_guide_step` xi
WHERE xi.`source` = 'rxp' AND xi.`quest_id` = 39776 AND xi.`objective_index` = 3 AND xi.`action` = 'kill' AND xi.`npc_id` = 97013
    AND NOT EXISTS (SELECT 1 FROM `bot_guide_step` t WHERE t.`source` = xi.`source` AND t.`guide` = xi.`guide`
        AND t.`action` = 'turnin' AND t.`quest_id` = xi.`quest_id`);

-- "The Underking Comes": the cast row names the horn's extra action button spell, which a bot does not know. The objective
-- counts gossip hellos with Rivermane Tauren, whose script gives the credit, so the row is a talk with them.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 100520, `spell_id` = NULL
WHERE `source` = 'rxp' AND `action` = 'cast' AND `quest_id` = 42104 AND `spell_id` = 210891;

DELETE p FROM `bot_guide_step_point` p LEFT JOIN `bot_guide_step` s ON s.`id` = p.`step_id` WHERE s.`id` IS NULL;

-- The RestedXP rows of the talk with Flight Master Doecha carry the point of the slope that leads down to her, over which the ground a
-- walk can end on lies 25 yd higher. They take the place she stands at.
UPDATE `bot_guide_step` SET `map_id` = 2694, `area_id` = 15355, `loc_uimap` = 2413, `x` = 54.20, `y` = 53.23, `world_z` = NULL, `world_x` = -160.03, `world_y` = -517.88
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
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = 184805, `x` = 55.77, `y` = 12.63, `world_z` = NULL, `world_x` = 1363.12, `world_y` = -4911.34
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

-- The War Within Recap: the rows at the Tome of History take one point per faction, the Tome in its capital. The addon lists the Tomes of
-- five cities as alternatives, and the import gives an accept and the talk after it different ones.
DELETE p FROM `bot_guide_step_point` p JOIN `bot_guide_step` s ON s.`id` = p.`step_id`
WHERE s.`source` = 'rxp' AND s.`guide` LIKE '%War Within Recap%'
  AND (s.`quest_id` IN (91843, 93929) OR (s.`quest_id` = 91864 AND (s.`action` = 'accept' OR s.`objective_index` = 1)));
UPDATE `bot_guide_step` SET `map_id` = 0, `area_id` = 1519, `loc_uimap` = 84, `x` = 64.17, `y` = 16.65, `world_z` = NULL, `world_x` = -8188.7, `world_y` = 607.96
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `faction` <> 'Horde'
  AND (`quest_id` IN (91843, 93929) OR (`quest_id` = 91864 AND (`action` = 'accept' OR `objective_index` = 1)));
UPDATE `bot_guide_step` SET `map_id` = 1, `area_id` = 1637, `loc_uimap` = 85, `x` = 53.53, `y` = 58.42, `world_z` = NULL, `world_x` = 1827, `world_y` = -4455
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `faction` = 'Horde'
  AND (`quest_id` IN (91843, 93929) OR (`quest_id` = 91864 AND (`action` = 'accept' OR `objective_index` = 1)));

-- The rows of "Rupture" (79106) that end by reaching a place take the place their credit is given at: the addon's points are the turns of
-- the way there, on another floor of the city. The city is uiMap 2305, the sewers 2306.
DELETE p FROM `bot_guide_step_point` p JOIN `bot_guide_step` s ON s.`id` = p.`step_id`
WHERE s.`source` = 'rxp' AND s.`guide` LIKE '%War Within Recap%' AND s.`quest_id` = 79106 AND s.`action` IN ('kill', 'objective') AND s.`objective_index` IN (1, 2);
UPDATE `bot_guide_step` SET `world_z` = NULL, `world_x` = 2264, `world_y` = -1381, `loc_uimap` = 2305
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79106 AND `action` IN ('kill', 'objective') AND `objective_index` = 1;
UPDATE `bot_guide_step` SET `world_z` = NULL, `world_x` = 2274, `world_y` = -1383, `loc_uimap` = 2306
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79106 AND `action` IN ('kill', 'objective') AND `objective_index` = 2;

-- "Breach" (79105): the addon's rows name a point beside the walkway and no uiMap; the nerubians and the citizens stand around the plaza.
UPDATE `bot_guide_step` SET `world_z` = NULL, `world_x` = 2259, `world_y` = -1442, `loc_uimap` = 2305
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79105 AND `action` IN ('kill', 'talk') AND `map_id` = 2731;
DELETE p FROM `bot_guide_step_point` p JOIN `bot_guide_step` s ON s.`id` = p.`step_id`
WHERE s.`source` = 'rxp' AND s.`guide` LIKE '%War Within Recap%' AND s.`quest_id` = 79105 AND s.`action` = 'kill';
INSERT INTO `bot_guide_step_point` (`step_id`, `idx`, `map_id`, `x`, `y`, `z`, `source`)
SELECT s.`id`, p.`idx`, 2731, p.`x`, p.`y`, p.`z`, 'spawns'
FROM (SELECT MIN(`id`) AS `id` FROM `bot_guide_step`
      WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79105 AND `action` = 'kill' GROUP BY `guide`, `step_order`) s
JOIN (SELECT 0 AS `idx`, 2239 AS `x`, -1481 AS `y`, 2035 AS `z`
      UNION ALL SELECT 1, 2238, -1507, 2031
      UNION ALL SELECT 2, 2294, -1518, 2030
      UNION ALL SELECT 3, 2318, -1496, 2029
      UNION ALL SELECT 4, 2293, -1469, 2033
      UNION ALL SELECT 5, 2324, -1372, 2035
      UNION ALL SELECT 6, 2294, -1379, 2036
      UNION ALL SELECT 7, 2258, -1397, 2037
      UNION ALL SELECT 8, 2229, -1417, 2038) p;

-- "State of the Union" (78459): the addon's `.skipgossipid` 122306 is Merrix's greeting after the talk; the option that counts is 122305.
UPDATE `bot_guide_step` SET `gossip_option_id` = 122305
WHERE `source` = 'rxp' AND `quest_id` = 78459 AND `action` = 'talk' AND `objective_index` = 1 AND `npc_id` = 217861 AND `gossip_option_id` = 122306;

-- "Breach" (79105), "Citizens saved": the ten citizens on the plaza with their own points. The addon gives names only, four of them of citizens who
-- stand nowhere on this map; three of those rows take the other citizens, the fourth goes.
UPDATE `bot_guide_step` SET `npc_id` = 222425, `world_z` = NULL, `world_x` = 2318, `world_y` = -1528
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79105 AND `action` = 'talk' AND `npc_name` = 'Professor Pallin';
UPDATE `bot_guide_step` SET `npc_id` = 222424, `world_z` = NULL, `world_x` = 2303, `world_y` = -1519
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79105 AND `action` = 'talk' AND `npc_name` = 'Sabriana Sorrowgaze';
UPDATE `bot_guide_step` SET `npc_id` = 222426, `world_z` = NULL, `world_x` = 2294, `world_y` = -1529
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79105 AND `action` = 'talk' AND `npc_name` = 'Lianna Tai';
UPDATE `bot_guide_step` SET `npc_id` = 222474, `world_z` = NULL, `world_x` = 2277, `world_y` = -1521
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79105 AND `action` = 'talk' AND `npc_name` = 'Glaciela Rimebang';
UPDATE `bot_guide_step` SET `npc_id` = 222446, `world_z` = NULL, `world_x` = 2299, `world_y` = -1480, `npc_name` = 'Sandra Bartan'
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79105 AND `action` = 'talk' AND `npc_name` IN ('Imindril Spearsong', 'Sandra Bartan');
UPDATE `bot_guide_step` SET `npc_id` = 222447, `world_z` = NULL, `world_x` = 2301, `world_y` = -1467, `npc_name` = 'Ol\' Toomba'
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79105 AND `action` = 'talk' AND `npc_name` IN ('Tassia Whisperglen', 'Ol\' Toomba');
UPDATE `bot_guide_step` SET `npc_id` = 222445, `world_z` = NULL, `world_x` = 2277, `world_y` = -1464, `npc_name` = 'Amisi Azuregaze'
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79105 AND `action` = 'talk' AND `npc_name` IN ('Aerith Primrose', 'Amisi Azuregaze');
UPDATE `bot_guide_step` SET `npc_id` = 222473, `world_z` = NULL, `world_x` = 2247, `world_y` = -1459
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79105 AND `action` = 'talk' AND `npc_name` = 'Fialla Sweetberry';
UPDATE `bot_guide_step` SET `npc_id` = 222433, `world_z` = NULL, `world_x` = 2225, `world_y` = -1462
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79105 AND `action` = 'talk' AND `npc_name` = 'Lucian Trias';
UPDATE `bot_guide_step` SET `npc_id` = 222449, `world_z` = NULL, `world_x` = 2220, `world_y` = -1479
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79105 AND `action` = 'talk' AND `npc_name` = 'Kizi Copperclip';
DELETE FROM `bot_guide_step`
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 79105 AND `action` = 'talk' AND `npc_name` = 'Mei Francis';

-- "Urgent Recovery" (78531): the addon names the credit 214512, which stands nowhere; five objects and the sheep give it, each at its row's point.
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 414957
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 78531 AND `npc_id` = 214512 AND ABS(`world_x` - 2031) < 3 AND ABS(`world_y` + 920) < 3;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 414871
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 78531 AND `npc_id` = 214512 AND ABS(`world_x` - 2000) < 3 AND ABS(`world_y` + 980) < 3;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 414927
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 78531 AND `npc_id` = 214512 AND ABS(`world_x` - 2053) < 3 AND ABS(`world_y` + 1021) < 3;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 414919
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 78531 AND `npc_id` = 214512 AND ABS(`world_x` - 2073) < 3 AND ABS(`world_y` + 951) < 3;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 415005
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 78531 AND `npc_id` = 214512 AND ABS(`world_x` - 2137) < 3 AND ABS(`world_y` + 932) < 3;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 214543, `npc_name` = 'Polymorphed Victim'
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 78531 AND `npc_id` = 214512 AND `npc_name` = 'Polymorphed Victim';
-- The seventh credit comes from the Tower Fragment, which aids two survivors: the addon's last point has nothing left to give.
DELETE FROM `bot_guide_step`
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `quest_id` = 78531 AND `npc_id` = 214512;

-- "Erratic Artifacts" (78532): the addon names the credit 214605, which stands nowhere; a click on a Damaged Arcane Relic (212795) gives it.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 212795, `npc_name` = 'Damaged Arcane Relic'
WHERE `source` = 'rxp' AND `quest_id` = 78532 AND `action` = 'kill' AND `npc_id` = 214605;

-- "Echoes of Compassion" (78462): the addon names the credits of the pool and of Ebona, which stand nowhere; the creatures that give them are
-- Findorn in the pool (217502, a click) and Ebona (216111, an option); the five injured earthen (215765, 223459) are clicked.
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = 215765, `npc_ids` = '215765,223459'
WHERE `source` = 'rxp' AND `quest_id` = 78462 AND `action` IN ('kill', 'talk') AND `npc_id` IN (215763, 215765);
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 217502, `npc_name` = 'Findorn'
WHERE `source` = 'rxp' AND `quest_id` = 78462 AND `action` = 'kill' AND `npc_id` = 217501;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 216111, `npc_name` = 'Ebona'
WHERE `source` = 'rxp' AND `quest_id` = 78462 AND `action` = 'kill' AND `npc_id` = 217506;

-- The recap's Dalaran and beach chapters list the corners of a patrol beside the quest rows, with no quest and no condition: a bot walks
-- each of them to its end before the quest's own rows.
DELETE p FROM `bot_guide_step_point` p JOIN `bot_guide_step` s ON s.`id` = p.`step_id`
WHERE s.`source` = 'rxp' AND s.`guide` LIKE '%War Within Recap%' AND s.`action` = 'objective' AND s.`sticky` = 1 AND s.`quest_id` IS NULL
  AND s.`only_cond` IS NULL AND s.`complete_cond` IS NULL;
DELETE FROM `bot_guide_step`
WHERE `source` = 'rxp' AND `guide` LIKE '%War Within Recap%' AND `action` = 'objective' AND `sticky` = 1 AND `quest_id` IS NULL
  AND `only_cond` IS NULL AND `complete_cond` IS NULL;

-- The recap is playable up to "Echoes of Compassion" (78462) and the Tome's talk after it; the next quest, "Calling the Stormriders", is a
-- dungeon run. From its accept row the bot goes on with the Isle of Dorn route.
DELETE FROM `bot_condition` WHERE `owner` = 'guide' AND `cond_id` = 917864752;
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`, `arg2`, `arg3`, `op`, `negate`, `raw`)
VALUES ('guide', 917864752, 0, 'quest_completed', 78462, NULL, NULL, NULL, 0, NULL);
DELETE j FROM `bot_guide_step_jump` j JOIN `bot_guide_step` s ON s.`id` = j.`step_id`
WHERE s.`source` = 'rxp' AND s.`guide` LIKE '%War Within Recap%' AND j.`cond_id` = 917864752;
INSERT INTO `bot_guide_step_jump` (`step_id`, `ord`, `on_complete`, `cond_id`, `target_order`, `target_guide`, `label`)
SELECT s.`id`, 0, 0, 917864752, NULL,
    IF(s.`faction` = 'Horde', 'RestedXP Speed Leveling\\a) Isle of Dorn Route', 'RestedXP Midnight\\bv) Isle of Dorn Route (A) 2'), 'Isle of Dorn Route'
FROM `bot_guide_step` s
WHERE s.`source` = 'rxp' AND s.`guide` LIKE '%War Within Recap%' AND s.`action` = 'accept' AND s.`quest_id` = 80022;
-- The Horde's copy of the route serves both factions and opens with the Alliance's quest in Stormwind (81930), a map the Horde has no route to: a guide
-- starts on the map of its first row, so the Horde's copy begins at its own row in Orgrimmar.
DELETE FROM `bot_guide_step`
WHERE `source` = 'rxp' AND `guide` = 'RestedXP Speed Leveling\\a) Isle of Dorn Route' AND `step_order` = 0 AND `quest_id` = 81930;
-- The Isle of Dorn route opens with the War Within introduction, whose Violent Impact, Secure the Beach and State of the Union the recap has played:
-- a character that comes from the recap starts at the row after "State of the Union" (78459).
DELETE j FROM `bot_guide_step_jump` j JOIN `bot_guide_step` s ON s.`id` = j.`step_id`
WHERE s.`source` = 'rxp' AND s.`guide` IN ('RestedXP Speed Leveling\\a) Isle of Dorn Route', 'RestedXP Midnight\\bv) Isle of Dorn Route (A) 2') AND j.`cond_id` = 917864752;
INSERT INTO `bot_guide_step_jump` (`step_id`, `ord`, `on_complete`, `cond_id`, `target_order`, `target_guide`, `label`)
SELECT s.`id`, 0, 0, 917864752, 138, NULL, 'After the recap'
FROM `bot_guide_step` s
WHERE s.`source` = 'rxp' AND s.`guide` IN ('RestedXP Speed Leveling\\a) Isle of Dorn Route', 'RestedXP Midnight\\bv) Isle of Dorn Route (A) 2') AND s.`step_order` <= 1;

-- The leveling order of the RestedXP guides: the Dragonflight intro, The Waking Shores, Val'sharah, Highmountain, The War Within Recap from
-- level 70, the Midnight route from level 80. The addon's Horde chain leaves The Waking Shores for a guide it does not have.
UPDATE `bot_guide_next` SET `next_guide` = 'RestedXP Midnight\\ba) Horde Val''sharah 2'
WHERE `source` = 'rxp' AND `guide` = 'RestedXP Midnight\\br) The Waking Shores Midnight (H) 2';
UPDATE `bot_guide_next` SET `next_guide` = 'RestedXP Midnight\\bc) Val''sharah Speedrun Midnight (A) 2'
WHERE `source` = 'rxp' AND `guide` = 'RestedXP Midnight\\br) The Waking Shores Midnight (A) 2';
UPDATE `bot_guide_next` SET `next_guide` = 'RestedXP Midnight\\bf) Tiragarde Sound Midnight (A) 2'
WHERE `source` = 'rxp' AND `guide` = 'RestedXP Midnight\\be) Highmountain Speedrun 2 Midnight (A) 2';
UPDATE `bot_guide_next` SET `next_guide` = 'RestedXP Midnight\\bc) Horde Silverpine Forest 2'
WHERE `source` = 'rxp' AND `guide` = 'RestedXP Midnight\\bba) Horde Highmountain 2 2';
DELETE FROM `bot_guide_next` WHERE `source` = 'rxp' AND `guide` = 'RestedXP Speed Leveling\\a) Isle of Dorn Route';
INSERT INTO `bot_guide_next` (`source`, `guide`, `next_guide`)
VALUES ('rxp', 'RestedXP Speed Leveling\\a) Isle of Dorn Route', 'RestedXP Midnight\\caa) Midnight Intro Route (H)');

-- Their level bands: a guide of an older expansion and a starting experience end at level 70, where the bot leaves the guide it is on, and
-- the order above is the order of `priority` within a band. A bot that has done Highmountain below level 70 goes on with the addon's next
-- chapters until it is 70.
UPDATE `bot_guide_map` SET `max_level` = 70
WHERE `source` = 'rxp' AND `max_level` = 90 AND `min_level` = 1 AND `guide` REGEXP '^RestedXP (Midnight|Speed Leveling).ab?[)] ';
UPDATE `bot_guide_map` SET `max_level` = 70
WHERE `source` = 'rxp' AND `max_level` IN (80, 90) AND `min_level` < 70 AND `guide` REGEXP '^RestedXP (Midnight|Speed Leveling).b[a-z0-9]*[)] '
  AND `guide` NOT LIKE '%Recap%' AND `guide` NOT LIKE '%Isle of Dorn%' AND `guide` NOT LIKE '%70-80%';
UPDATE `bot_guide_map` SET `min_level` = 10, `priority` = CASE
    WHEN `guide` LIKE '%) DF % Intro Midnight (_) 2' THEN 69900
    WHEN `guide` LIKE '%The Waking Shores Midnight (_) 2' THEN 69890
    WHEN `guide` LIKE '%Val''sharah%' THEN 69880
    WHEN `guide` LIKE '%bb) Horde Highmountain 2' OR `guide` LIKE '%Highmountain Speedrun Midnight 1 (A) 2' THEN 69870
    ELSE 69860 END
WHERE `source` = 'rxp' AND `guide` IN (
    'RestedXP Midnight\\ba) DF Alliance Intro Midnight (A) 2', 'RestedXP Midnight\\bq) DF Horde Intro Midnight (H) 2',
    'RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2', 'RestedXP Midnight\\br) The Waking Shores Midnight (H) 2',
    'RestedXP Midnight\\bc) Val''sharah Speedrun Midnight (A) 2', 'RestedXP Midnight\\ba) Horde Val''sharah 2',
    'RestedXP Midnight\\bd) Highmountain Speedrun Midnight 1 (A) 2', 'RestedXP Midnight\\bb) Horde Highmountain 2',
    'RestedXP Midnight\\be) Highmountain Speedrun 2 Midnight (A) 2', 'RestedXP Midnight\\bba) Horde Highmountain 2 2');
UPDATE `bot_guide_map` SET `min_level` = 10, `priority` = CASE
    WHEN `guide` LIKE '%Tiragarde Sound Midnight (A) 2' OR `guide` LIKE '%Horde Silverpine Forest 2' THEN 69850
    WHEN `guide` LIKE '%Kun-Lai Summit 1 (A) 2' OR `guide` LIKE '%Horde Hillsbrad Foothills 2' THEN 69840
    ELSE 69830 END
WHERE `source` = 'rxp' AND `guide` IN (
    'RestedXP Midnight\\bf) Tiragarde Sound Midnight (A) 2', 'RestedXP Midnight\\bg) Kun-Lai Summit 1 (A) 2',
    'RestedXP Midnight\\bh) Kun-Lai Summit 2 Midnight (A) 2', 'RestedXP Midnight\\bc) Horde Silverpine Forest 2',
    'RestedXP Midnight\\bd) Horde Hillsbrad Foothills 2', 'RestedXP Midnight\\be) Horde Hinterlands 2');
-- 79 and not 80: guides of one band that name each other as the next are put in that chain's order whatever their priority, and the addon
-- chains the Isle of Dorn to the recap.
UPDATE `bot_guide_map` SET `min_level` = 70, `max_level` = 79, `priority` = 79900
WHERE `source` = 'rxp' AND `guide` IN ('RestedXP Midnight\\bw) War Within Recap (A) 2', 'RestedXP Midnight\\bv) War Within Recap (H) 2');
UPDATE `bot_guide_map` SET `min_level` = 70, `max_level` = 80, `priority` = 79800
WHERE `source` = 'rxp' AND `guide` = 'RestedXP Midnight\\bv) Isle of Dorn Route (A) 2';
DELETE FROM `bot_guide_map` WHERE `source` = 'rxp' AND `guide` = 'RestedXP Speed Leveling\\a) Isle of Dorn Route';
INSERT INTO `bot_guide_map` (`race`, `class`, `faction`, `min_level`, `max_level`, `source`, `guide`, `kind`, `priority`, `enabled`)
VALUES (0, 0, 2, 70, 80, 'rxp', 'RestedXP Speed Leveling\\a) Isle of Dorn Route', 'zone', 79800, 1);
UPDATE `bot_guide_map` SET `min_level` = 80, `max_level` = 90, `priority` = CASE
    WHEN `guide` LIKE '%caa) Midnight Intro Route%' THEN 89900
    WHEN `guide` LIKE '%cab) Eversong Woods Route%' THEN 89890
    WHEN `guide` LIKE '%cac) Eversong Woods Route%' THEN 89880
    WHEN `guide` LIKE '%cb) Arator Route%' THEN 89870
    WHEN `guide` LIKE '%cca) Harandar Route%' THEN 89860
    WHEN `guide` LIKE '%ccb) Harandar Route%' THEN 89850
    WHEN `guide` LIKE '%cd) Zul''Aman Route%' THEN 89840
    ELSE 89830 END
WHERE `source` = 'rxp' AND `guide` REGEXP '^RestedXP Midnight.(caa[)] Midnight Intro Route [(][AH][)]|cab[)] Eversong Woods Route [(][AH][)]|cac[)] Eversong Woods Route [(][AH][)] 2|cb[)] Arator Route [(][AH][)]|cca[)] Harandar Route [(][AH][)]|ccb[)] Harandar Route [(][AH][)] 2|cd[)] Zul.Aman Route [(][AH][)]|ce[)] Voidstorm Route [(][AH][)])$';

-- Zygor's Horde rows of the Wild Coast repeat the Alliance rows' creatures: the Primal Proto-Drake 193806 credits the Alliance's quest 70123
-- and not "Primal Pests" (65453), and the Primal Proto-Whelp 193876 holds the scale of the Alliance's 70124 and not that of 65451. The rows
-- take the creatures that count, as the RestedXP rows do.
UPDATE `bot_guide_step` SET `npc_id` = 184869, `npc_ids` = '184869,190056,195639'
WHERE `source` = 'zygor' AND `quest_id` = 65453 AND `action` = 'kill' AND `npc_id` = 193806;
UPDATE `bot_guide_step` SET `npc_id` = 184862, `npc_ids` = '184862,195597'
WHERE `source` = 'zygor' AND `quest_id` = 65451 AND `action` = 'kill' AND `npc_id` = 193876;

-- "Core Collapse": both guides point the defense at the far end of the bridge, where this server's map has only the ground 55 yards below
-- the bridge. The rows take the middle of the four defenses, an estimate.
UPDATE `bot_guide_step` SET `x` = 31.64, `y` = 68.46, `world_z` = NULL, `world_x` = 1013.8, `world_y` = 1585.5
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 92662 AND `action` = 'objective' AND `objective_index` = 3;

-- "Mystic Mystery": RestedXP's row of the Unidentified Centaur names the Nokhud Marauders beside it and a point 80 yards away. The row
-- takes the centaur, its option and its place, as Zygor's does.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 190486, `npc_ids` = NULL, `npc_name` = 'Unidentified Centaur', `item_id` = NULL,
       `gossip_option_id` = 55390, `x` = 46.52, `y` = 63.25, `world_z` = NULL, `world_x` = -1810.7, `world_y` = 3229.3
WHERE `source` = 'rxp' AND `quest_id` = 66224 AND `objective_index` = 4 AND `action` IN ('kill', 'collect');
-- Its rows of Boku's Belongings collect the item from no creature: they take the bag, its option and its place, as Zygor's do.
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 376461, `item_id` = NULL, `gossip_option_id` = 56253, `x` = 44.55, `y` = 61.94, `world_z` = NULL, `world_x` = -1706.6, `world_y` = 3447.1
WHERE `source` = 'rxp' AND `quest_id` = 66224 AND `objective_index` = 2 AND `action` = 'collect';

-- "I'll Huff, I'll Puff...": the addon names no point for the Pufferfish, and the quest's own point has two of them. The rows take the
-- pool with seven.
UPDATE `bot_guide_step` SET `world_z` = NULL, `world_x` = 6461.0, `world_y` = 4507.0
WHERE `source` = 'rxp' AND `quest_id` = 40047 AND `action` = 'kill' AND `map_id` = 1220;

-- "Legion: The Legion Returns": the addon shows this step beside the way out of the Mage Tower, and the import gave it the first point of
-- that way, where nothing starts the quest. It takes the place of the Hero's Call Board, as the later step of the same quest does.
UPDATE `bot_guide_step` SET `x` = 62.21, `y` = 29.84, `world_z` = NULL, `world_x` = -8341.48, `world_y` = 642.018
WHERE `source` = 'rxp' AND `quest_id` = 40519 AND `action` = 'accept' AND `map_id` = 0 AND `world_x` BETWEEN -9002.5 AND -9000.5
  AND `world_y` BETWEEN 863 AND 866;

-- "The Norwington Festival": the first step is shown beside the way to the portal to Boralus and got the portal's surroundings as its
-- point. The scroll stands in Tiragarde Sound, where the step after the portal accepts the quest.
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `quest_id` = 48070 AND `action` = 'accept' AND `map_id` = 0;

-- "Fairbreeze Favors": the three citizens are helped by a word to the Injured Pet, a word to Mr. Fluff and the five tomes, none of them a
-- creature to kill. Each step keeps the addon's own count of
-- citizens as its end.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 243960, `npc_name` = 'Injured Pet', `sticky` = 0
WHERE `source` = 'rxp' AND `quest_id` = 86739 AND `objective_index` = 4 AND `action` = 'kill' AND `world_x` BETWEEN 7282 AND 7285;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 244042, `npc_name` = 'Mr. Fluff', `sticky` = 0
WHERE `source` = 'rxp' AND `quest_id` = 86739 AND `objective_index` = 4 AND `action` = 'kill' AND `world_x` BETWEEN 7309 AND 7312;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 536899
WHERE `source` = 'rxp' AND `quest_id` = 86739 AND `objective_index` = 4 AND `action` = 'kill' AND `world_x` BETWEEN 7340 AND 7344;

-- "Unlimited": the bar's Void Power comes from the Void Tears, which the addons name in their text only. The
-- addons' point lies over a floor nothing can stand on; the rows take the lowest tear's.
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = 247110, `npc_name` = 'Void Tear', `item_id` = NULL, `world_z` = NULL, `world_x` = 280, `world_y` = -20
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 91341 AND `objective_index` = 1 AND `action` IN ('collect', 'objective', 'talk');

-- "The Dragon Isles Await": the Lost Dragonscale is an optional way to Wrathion that only a player with the item has; its credit 228215 is
-- no creature to kill. The next step walks to Wrathion.
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `quest_id` = 65436 AND `action` = 'kill' AND `objective_index` = 1 AND `npc_id` = 228215;

-- "The Courage of One's Convictions": the citadel's Qalashi of the campaign are the ones the addons name; the import took other
-- creatures with the same credit, of the maximum level, which a player on the quest does not see.
UPDATE `bot_guide_step` SET `npc_id` = 186892, `npc_ids` = '186892,190079,189734,189768,195187,191597,190116'
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 65939 AND `objective_index` = 3 AND `action` = 'kill' AND `npc_id` IN (187599, 196336, 187867, 199298);

-- "No Prayer for the Wicked": over the addons' point for the Stellar Vortex the height probe finds a surface 7 yd above the floor.
-- The row's point is on the way from Sinewshredder, 7 yd before the vortex.
UPDATE `bot_guide_step` SET `world_z` = NULL, `world_x` = 2182, `world_y` = 2115.4
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 86565 AND `objective_index` = 3 AND `action` IN ('objective', 'kill') AND `map_id` = 2771
  AND `world_x` BETWEEN 2186 AND 2189 AND `world_y` BETWEEN 2117 AND 2120;

-- "No Prayer for the Wicked": the addons' point for the first objective is at the edge of a roof, from under which a bot cannot take
-- off for Sinewshredder, who stands 30 yd above. The row's point is 4 yd nearer to Lothraxion, under open sky.
UPDATE `bot_guide_step` SET `world_z` = NULL, `world_x` = 2194.4, `world_y` = 2016
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 86565 AND `objective_index` = 1 AND `action` = 'objective' AND `map_id` = 2771
  AND `world_x` BETWEEN 2195 AND 2198 AND `world_y` BETWEEN 2011 AND 2014;

-- "The Shadow of His Wings": the addon has a waypoint at Cygenoth's place as a step of its own before the kill step. Cygenoth
-- attacks a player on the quest who comes near, and a bot on a travel step breaks off from him. The kill step has the same point.
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `action` = 'objective' AND `quest_id` IS NULL AND `arrive_radius` = 140
  AND `map_id` = 2444 AND `world_x` BETWEEN 2953 AND 2954 AND `world_y` BETWEEN 1859 AND 1860;

-- The addon lists Ohn'ahran Plains, The Azure Span and Thaldraszus under "Level 10-80 (W/O Chromie Time)". A bot levels in Chromie Time,
-- whose chain goes from The Waking Shores to Val'sharah and Highmountain, so these guides are never offered to it.
DELETE FROM `bot_condition` WHERE `owner` = 'guide' AND `cond_id` = 328591941;
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`, `arg2`, `arg3`, `op`, `negate`, `raw`)
VALUES ('guide', 328591941, 0, 'never', NULL, NULL, NULL, NULL, 0, 'Level 10-80 (W/O Chromie Time)');
DELETE FROM `bot_guide_valid` WHERE `source` = 'rxp' AND `cond_id` = 328591941;
INSERT INTO `bot_guide_valid` (`source`, `guide`, `cond_id`)
SELECT DISTINCT `source`, `guide`, 328591941 FROM `bot_guide_map`
WHERE `source` = 'rxp' AND `guide` REGEXP '^RestedXP (Midnight|Speed Leveling).b[stu][)] (Ohn.ahran Plains|The Azure Span|Thaldraszus) Midnight'
ON DUPLICATE KEY UPDATE `cond_id` = VALUES(`cond_id`);
UPDATE `bot_guide_next` SET `next_guide` = 'RestedXP Speed Leveling\\bc) Val''sharah Speedrun Midnight (A)'
WHERE `source` = 'rxp' AND `guide` = 'RestedXP Speed Leveling\\br) The Waking Shores Midnight (A) 1';
UPDATE `bot_guide_next` SET `next_guide` = 'RestedXP Speed Leveling\\ba) Horde Val''sharah'
WHERE `source` = 'rxp' AND `guide` = 'RestedXP Speed Leveling\\br) The Waking Shores Midnight (H) 1';

-- "The Shadow of His Wings": the steps for "Cygenoth confronted" (objective 1) end when he turns hostile, and a bot leaves the fight of a
-- step it has done. The step that slays him comes to the same place and confronts him on the way.
DELETE s FROM `bot_guide_step` s JOIN (SELECT DISTINCT `source`, `guide` FROM `bot_guide_step`
  WHERE `quest_id` = 65691 AND `objective_index` = 2 AND `action` = 'kill') k ON k.`source` = s.`source` AND k.`guide` = s.`guide`
WHERE s.`quest_id` = 65691 AND s.`objective_index` = 1 AND s.`action` IN ('kill', 'objective');

-- "A Shattered Past": the addon's arrow points through the vaults are bare points without a height, and the floor found for one of them is
-- the citadel's, 150 yd above. The collect step after them has the same area.
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `action` = 'objective' AND `quest_id` IS NULL AND `sticky` = 1 AND `arrive_radius` = 10
  AND `map_id` = 2444 AND `world_x` BETWEEN 2150 AND 2475 AND `world_y` BETWEEN 2490 AND 2705;

-- "For the Benefit of the Queen": the addons' step for the ride waits at the ride's end. A bot that loses the ride (a logout, a server
-- restart) starts it again at Majordomo Selistra: the step is the talk with her that starts it, and ends with the ride's credit.
UPDATE `bot_guide_step` SET `action` = 'talk', `bound` = 1, `npc_id` = 186795, `npc_name` = 'Majordomo Selistra', `gossip_option_id` = 54941,
  `world_z` = NULL, `world_x` = 3721.86, `world_y` = 258.581
WHERE `quest_id` = 66114 AND `objective_index` = 1 AND `map_id` = 2444
  AND ((`source` = 'rxp' AND `action` = 'kill' AND `gossip_option_id` = 54941) OR (`source` = 'zygor' AND `action` = 'objective'));

-- "Training Wings": the addon's item 202194 is a satchel some players carry, not the way to choose a whelpling. The Ruby Whelpling
-- 193979 is clicked, as in the other addon's step.
UPDATE `bot_guide_step` SET `action` = 'talk', `item_id` = NULL, `npc_id` = 193979, `npc_name` = 'Ruby Whelpling', `in_vehicle` = 1
WHERE `source` = 'rxp' AND `action` = 'use' AND `quest_id` = 70061 AND `objective_index` = 1 AND `item_id` = 202194;

-- "Proto Problems": using the Black Locus also brings Hypoxicron, whose death is the quest's second objective. The locus row counts that
-- death, so a bot that holds the locus and lost the fight (a death, a logout) uses it again.
UPDATE `bot_guide_step` SET `objective_index` = 2
WHERE `source` = 'zygor' AND `quest_id` = 65898 AND `action` = 'click' AND `gameobject_id` = 376121 AND `objective_index` = 1;

-- "Shaky Grounds": the addon's one point is between the three Trapped Cavestones; a totem goes beside each of them.
UPDATE `bot_guide_step` SET `npc_id` = 195224, `npc_ids` = '195224,195566,195567'
WHERE `source` = 'rxp' AND `quest_id` = 70414 AND `action` = 'use' AND `item_id` = 198980;

-- "Rational Explanation": the RestedXP guides' points at the clues of Tranquillien are the objects a player clicks there. Each row clicks its
-- object, until the clues found reach the share the addon's line names for it.
DELETE FROM `bot_condition` WHERE `owner` = 'guide' AND `cond_id` IN (1852965901, 1852965902, 1852965903);
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`, `arg2`, `arg3`, `op`, `negate`, `raw`) VALUES
('guide', 1852965901, 0, 'objective_remaining', 86624, 2, 90, '<=', 0, NULL),
('guide', 1852965902, 0, 'objective_remaining', 86624, 2, 40, '<=', 0, NULL),
('guide', 1852965903, 0, 'objective_remaining', 86624, 2, 15, '<=', 0, NULL);
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 527101, `bound` = 1, `complete_cond` = 1852965901
WHERE `source` = 'rxp' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'objective'
  AND ABS(`world_x` - 5802.02) < 2 AND ABS(`world_y` + 4454.33) < 2;
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 544145, `bound` = 1, `complete_cond` = 1620599638
WHERE `source` = 'rxp' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'objective'
  AND ABS(`world_x` - 5781.93) < 2 AND ABS(`world_y` + 4455.27) < 2;
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 544143, `bound` = 1, `complete_cond` = 2104970316
WHERE `source` = 'rxp' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'objective'
  AND ABS(`world_x` - 6078.21) < 2 AND ABS(`world_y` + 4349.83) < 2;
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 505577, `bound` = 1, `complete_cond` = 1421867198
WHERE `source` = 'rxp' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'objective'
  AND ABS(`world_x` - 6050.59) < 2 AND ABS(`world_y` + 4360.19) < 2;
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 527099, `bound` = 1, `complete_cond` = 1852965902
WHERE `source` = 'rxp' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'objective'
  AND ABS(`world_x` - 5977.77) < 2 AND ABS(`world_y` + 4441.15) < 2;
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 527094, `bound` = 1, `complete_cond` = 448904768
WHERE `source` = 'rxp' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'objective'
  AND ABS(`world_x` - 5989.07) < 2 AND ABS(`world_y` + 4460.92) < 2;
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 544139, `bound` = 1, `complete_cond` = 1852965903
WHERE `source` = 'rxp' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'objective'
  AND ABS(`world_x` - 5928.19) < 2 AND ABS(`world_y` + 4484.46) < 2;
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 544144, `bound` = 1, `complete_cond` = 2130744512
WHERE `source` = 'rxp' AND `quest_id` = 86624 AND `objective_index` = 2 AND `action` = 'objective'
  AND ABS(`world_x` - 5921.28) < 2 AND ABS(`world_y` + 4510.82) < 2;

-- Its sticky line of Innkeeper Kalarin also names the journal the later rows click: the row ends when he is spoken with, as the plain
-- row of the same creature does, and the journal is left to its own rows.
UPDATE `bot_guide_step` SET `complete_cond` = 2024169347
WHERE `source` = 'rxp' AND `quest_id` = 86624 AND `objective_index` = 3 AND `action` = 'kill' AND `complete_cond` = 587230293;

-- "A Sight For Sore Eyes": the addon's lines mark the falcons with Granny's Flare Grenades (127030); the import gave the grenade row the other
-- quest of the same lines, "Children of the Night", in some guides and a row to fight the falcons beside it in others.
UPDATE `bot_guide_step` SET `quest_id` = 38646
WHERE `source` = 'rxp' AND `quest_id` = 38645 AND `action` = 'use' AND `item_id` = 127030 AND `objective_index` = 1;
DELETE p FROM `bot_guide_step_point` p JOIN `bot_guide_step` s ON s.`id` = p.`step_id`
WHERE s.`source` = 'rxp' AND s.`quest_id` = 38646 AND s.`action` = 'kill' AND s.`objective_index` = 1;
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `quest_id` = 38646 AND `action` = 'kill' AND `objective_index` = 1;

-- "Aiding Azure Span": the RestedXP routes that hand the quest in with the next step leave out the talk with the flight master, its one
-- objective. The talk follows the accept row in its step, with the accept row's id plus 900000000.
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `quest_id` = 65855 AND `action` = 'talk' AND `id` BETWEEN 900000000 AND 999999999;
INSERT INTO `bot_guide_step` (`id`, `source`, `guide`, `faction`, `level_min`, `level_max`, `step_order`, `action`, `quest_id`,
    `objective_index`, `npc_id`, `npc_name`, `coord_frame`, `coord_map`, `instance_map`, `floor`, `world_x`, `world_y`, `x`, `y`,
    `map_id`, `area_id`, `loc_source`, `loc_uimap`)
SELECT 900000000 + a.`id`, a.`source`, a.`guide`, a.`faction`, a.`level_min`, a.`level_max`, a.`step_order`, 'talk', a.`quest_id`,
    1, 189459, 'Arc Tel XVII', a.`coord_frame`, a.`coord_map`, a.`instance_map`, a.`floor`, -5341.6, 1457.75, 37.07, 60.82, a.`map_id`, a.`area_id`,
    a.`loc_source`, a.`loc_uimap`
FROM `bot_guide_step` a
WHERE a.`source` = 'rxp' AND a.`quest_id` = 65855 AND a.`action` = 'accept'
    AND NOT EXISTS (SELECT 1 FROM `bot_guide_step` t WHERE t.`source` = a.`source` AND t.`guide` = a.`guide`
        AND t.`quest_id` = a.`quest_id` AND t.`action` = 'talk');

-- Calling the Stormriders (80022): the RestedXP rows of the Voidstone Monstrosity name its kill credit, which has no spawn, and carry the
-- dungeon's entrance or its map point read on the Isle of Dorn. They name the Monstrosity (207207) at its place inside The Rookery, and the
-- first of them is done on the spot: the Stormrook Feather leads past Kyrioss and Stormguard Gorren, whose rows are for an open objective.
UPDATE `bot_guide_step` SET `npc_id` = 207207, `npc_name` = 'Voidstone Monstrosity', `sticky` = 0, `map_id` = 2648, `area_id` = NULL, `loc_uimap` = 2320,
    `x` = 57.01, `y` = 59.74, `world_z` = NULL, `world_x` = 2775, `world_y` = -1613, `loc_source` = 'manual'
WHERE `source` = 'rxp' AND `quest_id` = 80022 AND `action` = 'kill' AND `objective_index` = 3;
-- Zygor's rows of the same objective name neither the Monstrosity nor its floor.
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = 207207, `npc_name` = 'Voidstone Monstrosity', `map_id` = 2648, `area_id` = NULL, `loc_uimap` = 2320,
    `x` = 57.01, `y` = 59.74, `world_z` = NULL, `world_x` = 2775, `world_y` = -1613, `loc_source` = 'manual'
WHERE `source` = 'zygor' AND `quest_id` = 80022 AND `action` IN ('objective', 'kill') AND `objective_index` = 3;
DELETE FROM `bot_condition` WHERE `owner` = 'guide' AND `cond_id` = 328591927;
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`, `arg2`, `arg3`, `op`, `negate`, `raw`) VALUES
('guide', 328591927, 0, 'quest_active', 80022, NULL, NULL, NULL, 0, NULL),
('guide', 328591927, 0, 'objective_remaining', 80022, 3, 0, '==', 1, NULL);
UPDATE `bot_guide_step` SET `only_cond` = 328591927
WHERE `source` = 'rxp' AND `action` = 'kill' AND `quest_id` IS NULL AND `only_cond` = 2090128953 AND `npc_name` IN ('Kyrioss', 'Stormguard Gorren');

-- Return to the Coreway (78545): the objective is reached in Dornogal, where the quest is turned in; some editions carry the point of the
-- quest giver at the meadery.
UPDATE `bot_guide_step` s JOIN `bot_guide_step` t ON t.`source` = s.`source` AND t.`guide` = s.`guide` AND t.`quest_id` = s.`quest_id` AND t.`action` = 'turnin'
   SET s.`map_id` = t.`map_id`, s.`area_id` = t.`area_id`, s.`loc_uimap` = t.`loc_uimap`, s.`x` = t.`x`, s.`y` = t.`y`, s.`world_z` = NULL, s.`world_x` = t.`world_x`, s.`world_y` = t.`world_y`
WHERE s.`source` = 'rxp' AND s.`quest_id` = 78545 AND s.`action` = 'kill' AND s.`npc_id` = 217873;

-- Recap: Shadowy Pursuits (91868): the Tome of History offers it and takes it back, so its rows are no dead rows.
DELETE FROM `bot_guide_step_defect` WHERE `owner` = 'guide' AND `quest_id` = 91868 AND `kind` IN ('no_starter', 'no_ender');

-- Void Walk With Me (86636): the delve's rows. The entry objective is credited inside The Shadow Enclave (map 2952), so its row points
-- there; the outdoor row at the cave's end is only for a bot that has not entered. The Delvers' Supplies' credit has no spawn: any
-- creature whose gossip gives it at the point does. The combat role is an option of Valeera Sanguinar (248567), and the Stolen
-- Knowledge is Lord Antenorian's (246717) loot, not a find in the Ruins of Deatholme.
DELETE FROM `bot_condition` WHERE `owner` = 'guide' AND `cond_id` IN (328591950, 328591951);
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`, `arg2`, `arg3`, `op`, `negate`, `raw`) VALUES
('guide', 328591950, 0, 'in_scenario', 3154, NULL, NULL, NULL, 0, NULL),
('guide', 328591950, 0, 'quest_active', 86636, NULL, NULL, NULL, 1, NULL),
('guide', 328591951, 0, 'quest_active', 86636, NULL, NULL, NULL, 0, NULL),
('guide', 328591951, 0, 'objective_remaining', 86636, 1, 0, '==', 1, NULL);
UPDATE `bot_guide_step` SET `map_id` = 2952, `area_id` = NULL, `loc_uimap` = 2502, `loc_source` = 'manual',
    `x` = 19.74, `y` = 66.83, `world_z` = NULL, `world_x` = -17.399, `world_y` = 233.831
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 86636 AND `action` = 'objective' AND `objective_index` = 1;
UPDATE `bot_guide_step` SET `only_cond` = 328591951
WHERE `source` = 'zygor' AND `quest_id` = 86636 AND `action` = 'objective' AND `objective_index` IS NULL;
UPDATE `bot_guide_step` SET `action` = 'objective', `npc_id` = NULL, `npc_name` = NULL
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 86636 AND `action` IN ('kill', 'click') AND `objective_index` = 2;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 248567, `npc_name` = 'Valeera Sanguinar', `gossip_option_id` = -63633152
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 86636 AND `action` = 'objective' AND `objective_index` = 3;
UPDATE `bot_guide_step` SET `action` = 'collect', `item_id` = 253153, `npc_id` = 246717, `npc_name` = 'Lord Antenorian', `map_id` = 2952, `area_id` = NULL,
    `loc_uimap` = 2502, `loc_source` = 'manual', `x` = 61.81, `y` = 35.33, `world_z` = NULL, `world_x` = 127.482, `world_y` = -56.489
WHERE `source` = 'zygor' AND `quest_id` = 86636 AND `action` = 'objective' AND `objective_index` = 5;
-- The RestedXP guides without a delve section send the player in and wait for the turn-in: they get the four rows of the visit after
-- their entry row. The ids are the entry row's plus 900000000 and up.
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `quest_id` = 86636 AND `id` BETWEEN 900000000 AND 999999999;
INSERT INTO `bot_guide_step` (`id`, `source`, `guide`, `faction`, `level_min`, `level_max`, `step_order`, `action`, `quest_id`,
    `objective_index`, `item_id`, `npc_id`, `npc_name`, `gossip_option_id`, `coord_frame`, `coord_map`, `floor`, `world_x`, `world_y`, `x`, `y`,
    `map_id`, `loc_source`, `loc_uimap`, `only_cond`)
SELECT 900000000 + a.`id` + v.`n`, a.`source`, a.`guide`, a.`faction`, a.`level_min`, a.`level_max`, a.`step_order`, v.`action`, a.`quest_id`,
    v.`n` + 2, v.`item_id`, v.`npc_id`, v.`npc_name`, v.`option_id`, a.`coord_frame`, '2502', a.`floor`, v.`world_x`, v.`world_y`, v.`x`, v.`y`,
    2952, 'manual', 2502, a.`only_cond`
FROM `bot_guide_step` a
JOIN (SELECT 0 AS `n`, 'objective' AS `action`, NULL AS `item_id`, NULL AS `npc_id`, NULL AS `npc_name`, NULL AS `option_id`, -30.574 AS `world_x`, 134.572 AS `world_y`, 34.12 AS `x`, 69.69 AS `y`
    UNION ALL SELECT 1, 'talk', NULL, 248567, 'Valeera Sanguinar', -63633152, -30.574, 134.572, 34.12, 69.69
    UNION ALL SELECT 2, 'kill', NULL, 246717, 'Lord Antenorian', NULL, 127.482, -56.489, 61.81, 35.33
    UNION ALL SELECT 3, 'collect', 253153, 246717, 'Lord Antenorian', NULL, 127.482, -56.489, 61.81, 35.33) v
WHERE a.`source` = 'rxp' AND a.`quest_id` = 86636 AND a.`action` = 'objective' AND a.`objective_index` = 1
    AND NOT EXISTS (SELECT 1 FROM `bot_guide_step` t WHERE t.`source` = a.`source` AND t.`guide` = a.`guide`
        AND t.`quest_id` = a.`quest_id` AND t.`objective_index` = 4);
-- The rows of the tiered run (its Void Focuses, Darkcallers and Devoted) are not for the quest's visit.
UPDATE `bot_guide_step` SET `only_cond` = 328591950 WHERE `source` = 'rxp' AND `only_cond` = 1977490247 AND `map_id` = 2952;

-- Thaldraszus. If We Could Turn Back Time (66085): the talk is with the Siaszerathel who stands at the rift.
UPDATE `bot_guide_step` SET `npc_id` = 186843 WHERE `source` = 'zygor' AND `quest_id` = 66085 AND `objective_index` = 2 AND `npc_id` = 187339;
-- Where There's a Ward, There's a Way (70139): the north ward stone is an object of its own.
UPDATE `bot_guide_step` SET `gameobject_id` = 380872 WHERE `source` = 'zygor' AND `quest_id` = 70139 AND `objective_index` = 2 AND `gameobject_id` = 379662;
-- Resistance Isn't Futile (66030): the pocketwatch row heals the fighters; they have nothing to say, so the talk row beside it goes.
DELETE FROM `bot_guide_step` WHERE `source` = 'zygor' AND `quest_id` = 66030 AND `action` = 'talk' AND `npc_id` = 187341;
-- A Claw in Need (71095): the artifact is one of the things on the floor of the tower's top, where the guide's own point has no floor.
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 381952, `gossip_option_id` = NULL, `world_z` = NULL, `world_x` = -2792, `world_y` = 502
 WHERE `source` = 'zygor' AND `quest_id` = 71095 AND `objective_index` = 2 AND `action` = 'objective';
-- Race Through Time! (66038): the third time's point is its portal.
UPDATE `bot_guide_step` SET `world_z` = NULL, `world_x` = 960.6, `world_y` = 2096.7 WHERE `source` = 'rxp' AND `quest_id` IS NULL AND `loc_uimap` = 2088 AND `map_id` = 2512;
-- Eyes and Ears (66166): the first credit is a click on the Consortium Ledger, whose table stands over another floor.
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 377118, `npc_id` = NULL, `npc_name` = 'Consortium Ledger'
 WHERE `source` = 'rxp' AND `quest_id` = 66166 AND `objective_index` = 1 AND `action` = 'kill';
-- Eyes and Ears (66166): the guides have no row for the talk with the transmogrifier, Warpweaver Dayelis 185570. It names
-- the talk's credit, as the RestedXP rows of the quest do, and follows the bank.
DELETE FROM `bot_guide_step` WHERE `id` >= 910000000 AND `quest_id` = 66166 AND `objective_index` = 4;
INSERT INTO `bot_guide_step` (`id`, `source`, `guide`, `faction`, `level_min`, `level_max`, `step_order`, `action`, `quest_id`, `objective_index`,
    `npc_id`, `npc_name`, `coord_frame`, `coord_map`, `floor`, `world_x`, `world_y`, `x`, `y`, `map_id`, `loc_source`, `loc_uimap`, `only_cond`)
SELECT 910000000 + a.`id`, a.`source`, a.`guide`, a.`faction`, a.`level_min`, a.`level_max`, a.`step_order`, 'kill', 66166, 4,
    254060, 'Warpweaver Dayelis', a.`coord_frame`, a.`coord_map`, a.`floor`, 105.6, -1282.5, 74.44, 56.05, a.`map_id`, 'manual', a.`loc_uimap`, a.`only_cond`
FROM `bot_guide_step` a
WHERE a.`quest_id` = 66166 AND a.`objective_index` = 2
    AND NOT EXISTS (SELECT 1 FROM `bot_guide_step` t WHERE t.`source` = a.`source` AND t.`guide` = a.`guide` AND t.`quest_id` = 66166 AND t.`objective_index` = 4);

-- Eversong Woods and Zul'Aman rows that name no creature, object or item for the thing the player uses there.
-- "The Dark Part of the Woods" (91349): the counterspell is the quest's item, used on the tested animals.
UPDATE `bot_guide_step` SET `action` = 'use', `item_id` = 248244, `npc_id` = NULL, `npc_name` = NULL, `npc_ids` = NULL
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 91349 AND `objective_index` = 1 AND `action` IN ('talk', 'kill');
-- "Dawnstar Defense" (92397) and "Leave Ashes in Your Wake" (90554): every object at the place fills the bar.
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 572475, `npc_ids` = '572475,572477,577702'
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 92397 AND `objective_index` = 1 AND `action` = 'objective';
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 549420, `npc_ids` = '549420,549421,549422,549423'
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 90554 AND `objective_index` = 1 AND `action` = 'objective';
-- "And Then They Came" (92398): the talk starts the waves (first objective), the ent ends them (second).
UPDATE `bot_guide_step` SET `objective_index` = 1 WHERE `source` = 'zygor' AND `quest_id` = 92398 AND `action` = 'talk' AND `npc_id` = 252599;
UPDATE `bot_guide_step` SET `npc_id` = 252798, `npc_name` = 'Rampaging Lightbloom Ent', `gossip_option_id` = NULL
WHERE `source` = 'zygor' AND `quest_id` = 92398 AND `objective_index` = 2 AND `action` = 'kill' AND `npc_id` IS NULL;
-- "A Fish!" (91271): the guide names a fishing spell that is on no skill line; the player casts Fishing.
UPDATE `bot_guide_step` SET `spell_id` = 131474 WHERE `source` = 'zygor' AND `quest_id` = 91271 AND `action` = 'cast' AND `spell_id` = 1239033;
-- "Scattered in Sunbeams" (87400): the three pieces of evidence are a flower, a research log and Mirveda. RestedXP has one row for the three.
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 516462, `bound` = 1
WHERE `source` = 'zygor' AND `quest_id` = 87400 AND `objective_index` = 1 AND `action` = 'objective' AND `world_y` BETWEEN -4800 AND -4770;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 238097, `npc_name` = 'Mirveda'
WHERE `source` = 'zygor' AND `quest_id` = 87400 AND `objective_index` = 1 AND `action` = 'objective' AND `world_y` BETWEEN -4720 AND -4700;
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 516462, `npc_id` = NULL, `npc_name` = NULL
WHERE `source` = 'rxp' AND `quest_id` = 87400 AND `objective_index` = 1 AND `action` = 'kill' AND `npc_id` = 240628;
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `quest_id` = 87400 AND `id` BETWEEN 900000000 AND 999999999;
INSERT INTO `bot_guide_step` (`id`, `source`, `guide`, `faction`, `level_min`, `level_max`, `step_order`, `action`, `quest_id`,
    `objective_index`, `gameobject_id`, `npc_id`, `npc_name`, `coord_frame`, `coord_map`, `floor`, `world_x`, `world_y`, `x`, `y`,
    `map_id`, `loc_source`, `loc_uimap`, `only_cond`)
SELECT 900000000 + a.`id` + v.`n`, a.`source`, a.`guide`, a.`faction`, a.`level_min`, a.`level_max`, a.`step_order`, v.`action`, a.`quest_id`,
    1, v.`gameobject_id`, v.`npc_id`, v.`npc_name`, a.`coord_frame`, a.`coord_map`, a.`floor`, v.`world_x`, v.`world_y`, v.`x`, v.`y`,
    a.`map_id`, 'manual', a.`loc_uimap`, a.`only_cond`
FROM `bot_guide_step` a
JOIN (SELECT 0 AS `n`, 'talk' AS `action`, NULL AS `gameobject_id`, 238097 AS `npc_id`, 'Mirveda' AS `npc_name`, 5551.56 AS `world_x`, -4707.58 AS `world_y`, 51.53 AS `x`, 73.49 AS `y`
    UNION ALL SELECT 1, 'click', 516649, NULL, NULL, 5524.57, -4866.69, 53.22, 73.92) v
WHERE a.`source` = 'rxp' AND a.`quest_id` = 87400 AND a.`action` = 'click' AND a.`gameobject_id` = 516462;
-- "Blessing of Freedom" (90555): the rows name the captives, whose spawns give the floor of the cellars.
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = ELT(`objective_index`, 242808, 242807, 242809, 242810, 242817, 242818, 242806, 242812, 242804)
WHERE `source` = 'zygor' AND `quest_id` = 90555 AND `objective_index` BETWEEN 1 AND 9 AND `action` = 'objective';
-- "Dangerous Delicacies" (90486): the kelp is jumped on, the boar is a creature the player clicks and the skewer an object.
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = 242776, `npc_name` = 'Blisterskin Kelp'
WHERE `source` = 'zygor' AND `quest_id` = 90486 AND `objective_index` = 2 AND `action` = 'objective';
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 242780, `npc_name` = 'Prepared Saltleaf Boar', `gameobject_id` = NULL
WHERE `source` = 'zygor' AND `quest_id` = 90486 AND `action` = 'click' AND `gameobject_id` = 242780;
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 531184
WHERE `source` = 'zygor' AND `quest_id` = 90486 AND `objective_index` = 4 AND `action` = 'objective';
-- Kanza stands at her camp (258014) for the mushrooms of 93180 and at the picnic (258363) for the tea of 93181.
UPDATE `bot_guide_step` SET `npc_id` = 258014 WHERE `source` = 'rxp' AND `quest_id` = 93180 AND `objective_index` = 2 AND `npc_id` = 254719;
UPDATE `bot_guide_step` SET `npc_id` = 258363 WHERE `source` = 'rxp' AND `quest_id` = 93181 AND `objective_index` = 2 AND `npc_id` = 254719;
-- The rows above that need several uses hold until their objective is complete.
DELETE FROM `bot_condition` WHERE `owner` = 'guide' AND `cond_id` IN (328591961, 328591962, 328591963);
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`, `arg2`, `arg3`, `op`, `negate`, `raw`) VALUES
('guide', 328591961, 0, 'objective_remaining', 91349, 1, 0, '==', 0, NULL),
('guide', 328591962, 0, 'objective_remaining', 92397, 1, 0, '==', 0, NULL),
('guide', 328591963, 0, 'objective_remaining', 90554, 1, 0, '==', 0, NULL);
UPDATE `bot_guide_step` SET `bound` = 1, `complete_cond` = 328591961 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 91349 AND `objective_index` = 1 AND `action` = 'use';
UPDATE `bot_guide_step` SET `bound` = 1, `complete_cond` = 328591962 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 92397 AND `objective_index` = 1 AND `action` = 'click';
UPDATE `bot_guide_step` SET `bound` = 1, `complete_cond` = 328591963 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 90554 AND `objective_index` = 1 AND `action` = 'click' AND `sticky` = 0;
DELETE FROM `bot_condition` WHERE `owner` = 'guide' AND `cond_id` IN (328591964, 328591965, 328591966);
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`, `arg2`, `arg3`, `op`, `negate`, `raw`) VALUES
('guide', 328591964, 0, 'objective_remaining', 87400, 1, 2, '<=', 0, NULL),
('guide', 328591965, 0, 'objective_remaining', 87400, 1, 1, '<=', 0, NULL),
('guide', 328591966, 0, 'objective_remaining', 87400, 1, 0, '==', 0, NULL);
-- Bound rows of one step complete together, so the talk between the two clicks is not bound.
UPDATE `bot_guide_step` SET `bound` = IF(`action` = 'click', 1, 0),
    `complete_cond` = CASE WHEN `gameobject_id` = 516462 THEN 328591964 WHEN `gameobject_id` = 516649 THEN 328591966 ELSE 328591965 END
WHERE `source` = 'rxp' AND `quest_id` = 87400 AND `objective_index` = 1 AND `action` IN ('click', 'talk');
-- "A Quiet Walk Interrupted" (93178): the clue at the log bridge is an object, as in the RestedXP row.
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 616491, `npc_id` = NULL, `npc_name` = NULL, `npc_ids` = NULL
WHERE `source` = 'zygor' AND `quest_id` = 93178 AND `objective_index` = 3 AND `action` = 'talk' AND `npc_id` = 256094;
-- "Keys Are Optional" (91831): the credit creature has no spawn. The rows name the shackling post at their place, whose own height is the bot's goal.
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = CASE
    WHEN `world_y` < -7200 THEN 567168 WHEN `world_y` < -7000 THEN 572157 WHEN `world_x` > 4000 THEN 572158 ELSE 572159 END
WHERE `source` = 'rxp' AND `quest_id` = 91831 AND `objective_index` = 1 AND `action` = 'kill' AND `npc_id` = 250710;
-- Light Guide Us (86648): the RestedXP rows name the first officer's option, and one entry or the credit creature, for all eight officers.
-- Each row gets the officer who stands at its point and his own option.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 258559, `gossip_option_id` = 137985 WHERE `source` = 'rxp' AND `quest_id` = 86648 AND `objective_index` = 2 AND `world_y` BETWEEN -5089 AND -5083;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 258560, `gossip_option_id` = 137986 WHERE `source` = 'rxp' AND `quest_id` = 86648 AND `objective_index` = 2 AND `world_y` BETWEEN -5120 AND -5114;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 258561, `gossip_option_id` = 137987 WHERE `source` = 'rxp' AND `quest_id` = 86648 AND `objective_index` = 2 AND `world_y` BETWEEN -5138 AND -5132;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 258562, `gossip_option_id` = 137988 WHERE `source` = 'rxp' AND `quest_id` = 86648 AND `objective_index` = 2 AND `world_y` BETWEEN -5152 AND -5146;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 258563, `gossip_option_id` = 137989 WHERE `source` = 'rxp' AND `quest_id` = 86648 AND `objective_index` = 2 AND `world_y` BETWEEN -5254 AND -5248;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 258564, `gossip_option_id` = 137990 WHERE `source` = 'rxp' AND `quest_id` = 86648 AND `objective_index` = 2 AND `world_y` BETWEEN -5282 AND -5276;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 258565, `gossip_option_id` = 137991 WHERE `source` = 'rxp' AND `quest_id` = 86648 AND `objective_index` = 2 AND `world_y` BETWEEN -5333 AND -5327;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 258566, `gossip_option_id` = 137992 WHERE `source` = 'rxp' AND `quest_id` = 86648 AND `objective_index` = 2 AND `world_y` BETWEEN -5414 AND -5408;

-- Gods Before Us (86644): the riddle is done by either beast. The Zygor kill rows carry no quest and wait for an item that the quest log
-- counts, the RestedXP rows name Arator and the scene's objective; both get the beast and the riddle's objective.
UPDATE `bot_guide_step` SET `quest_id` = 86644, `objective_index` = 3, `complete_cond` = 2089140822 WHERE `source` = 'zygor' AND `quest_id` IS NULL AND `action` = 'kill' AND `npc_id` IN (244857, 244858);
UPDATE `bot_guide_step` SET `quest_id` = 86644, `objective_index` = 3, `complete_cond` = 2089140822 WHERE `source` = 'zygor' AND `quest_id` IS NULL AND `action` = 'collect' AND `item_id` IN (244143, 244144);
UPDATE `bot_guide_step` SET `npc_id` = 244858, `objective_index` = 3, `complete_cond` = 2089140822 WHERE `source` = 'rxp' AND `quest_id` = 86644 AND `npc_id` = 236610 AND `npc_name` = 'Spawn of Shadra';
UPDATE `bot_guide_step` SET `npc_id` = 244857, `objective_index` = 3, `complete_cond` = 2089140822 WHERE `source` = 'rxp' AND `quest_id` = 86644 AND `npc_id` = 236610 AND `npc_name` = 'Child of Hir''eek';
UPDATE `bot_guide_step` SET `objective_index` = 3, `complete_cond` = 2089140822 WHERE `source` = 'rxp' AND `quest_id` = 86644 AND `action` = 'collect' AND `item_id` IN (244143, 244144);
-- One touched tile matches them, and its gossip hello credits 240667: every tile row is worked as the RestedXP row of that objective.
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = 240667, `quest_id` = 86644, `objective_index` = 5, `complete_cond` = 1538356574 WHERE `source` = 'zygor' AND `action` = 'talk' AND `npc_id` IN (236650, 240685, 240697, 240707, 240708, 240709, 240710, 240711);

-- Rescue from the Shadows (86660): the RestedXP routes name two turn-in points; Zul'jarra (244588) stands at the second only.
UPDATE `bot_guide_step` SET `world_z` = NULL, `world_x` = 6213.46, `world_y` = -6931.69 WHERE `source` = 'rxp' AND `quest_id` = 86660 AND `action` = 'turnin' AND `world_y` BETWEEN -7001 AND -6999;

-- The Call of the Void (94530): the way out of the tomb is a click on Umbric's Portal (9121601). The named object gives the point its floor;
-- without it the point is taken at the surface height, which no walk out of the tomb reaches.
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 9121601, `npc_id` = NULL WHERE `source` = 'zygor' AND `quest_id` = 94530 AND `objective_index` = 3 AND `action` IN ('kill', 'use');
UPDATE `bot_guide_step` SET `action` = 'click', `gameobject_id` = 9121601, `npc_id` = NULL WHERE `source` = 'rxp' AND `quest_id` = 94530 AND `objective_index` = 3 AND `action` IN ('kill', 'use');

-- What's Left (86639): a survivor's gossip hello gives the credit; the Zygor row is worked as a hunt for them, as the RestedXP rows are, which name the
-- Bloom Propagator (240103) for them.
UPDATE `bot_guide_step` SET `action` = 'kill' WHERE `source` = 'zygor' AND `quest_id` = 86639 AND `objective_index` = 1 AND `action` = 'talk' AND `npc_id` = 240067;
UPDATE `bot_guide_step` SET `npc_id` = 240067 WHERE `source` = 'rxp' AND `quest_id` = 86639 AND `objective_index` = 1 AND `npc_id` = 240103 AND `npc_name` = 'Suncrown Survivor';

-- Techno-Magnetic Pulse (90852): the captives take the click; the Zygor rows name the vessel, whose throw is a button of the client.
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = 246096, `gameobject_id` = NULL WHERE `source` = 'zygor' AND `quest_id` = 90852 AND `objective_index` = 1 AND `gameobject_id` = 542832;
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = 245813, `gameobject_id` = NULL WHERE `source` = 'zygor' AND `quest_id` = 90852 AND `objective_index` = 2 AND `gameobject_id` = 542832;

-- The Mark of Sacrifice (92508): the RestedXP rows name the credit creature for each beast that carries the ink, at the giver's point.
-- Each row gets its beast's entry and the point of the Zygor row, which stands among them.
UPDATE `bot_guide_step` SET `npc_id` = 235560, `world_z` = NULL, `world_x` = 2134.07, `world_y` = 1827.57 WHERE `source` = 'rxp' AND `quest_id` = 92508 AND `objective_index` = 2 AND `npc_id` = 256954 AND `npc_name` = 'Duskcry Voidwalker';
UPDATE `bot_guide_step` SET `npc_id` = 235561, `world_z` = NULL, `world_x` = 2134.07, `world_y` = 1827.57 WHERE `source` = 'rxp' AND `quest_id` = 92508 AND `objective_index` = 2 AND `npc_id` = 256954 AND `npc_name` = 'Clawing Voidwalker';
UPDATE `bot_guide_step` SET `npc_id` = 235563, `world_z` = NULL, `world_x` = 2134.07, `world_y` = 1827.57 WHERE `source` = 'rxp' AND `quest_id` = 92508 AND `objective_index` = 2 AND `npc_id` = 256954 AND `npc_name` = 'Hovering Siphoid';
UPDATE `bot_guide_step` SET `npc_id` = 238369, `world_z` = NULL, `world_x` = 2134.07, `world_y` = 1827.57 WHERE `source` = 'rxp' AND `quest_id` = 92508 AND `objective_index` = 2 AND `npc_id` = 256954 AND `npc_name` = 'Whipwind Shredclaw';

-- Tell the People What You Have Seen (86890): Halduron Brightwing takes the talk; the RestedXP rows name the credit creature.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 250363, `gossip_option_id` = 135501 WHERE `source` = 'rxp' AND `quest_id` = 86890 AND `objective_index` = 2 AND `npc_id` = 241742;

-- What Doesn't Kill Them (90619): the RestedXP rows name other Ziny and Tuktuk entries at Brakko's point, with Brakko's option.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 246211, `gossip_option_id` = 135666, `world_z` = NULL, `world_x` = -629.9, `world_y` = -1878.6 WHERE `source` = 'rxp' AND `quest_id` = 90619 AND `npc_id` IN (251723, 246211);
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 246210, `gossip_option_id` = 135663, `world_z` = NULL, `world_x` = -635.4, `world_y` = -1866.5 WHERE `source` = 'rxp' AND `quest_id` = 90619 AND `npc_id` IN (251715, 246210);

-- "Altar History" (93050): each row names the altar that stands at its place; the RestedXP row of the last one named the quest giver.
UPDATE `bot_guide_step` SET `npc_id` = 257781 WHERE `source` = 'rxp' AND `quest_id` = 93050 AND `objective_index` = 4 AND `action` = 'kill' AND `npc_id` = 254146;
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = ELT(`objective_index`, 257776, 257779, 257780, 257781)
WHERE `source` = 'zygor' AND `quest_id` = 93050 AND `objective_index` BETWEEN 1 AND 4 AND `action` = 'objective';

-- The riding lessons (48004, 48939, 49036): the RestedXP addon mounts Cooper in a step beside the quest's accept, which names no objective,
-- so each accept row gets the row of the first objective behind it, at the place of the Zygor row. The ids are the accept row's plus 900000000.
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `quest_id` IN (48004, 48939, 49036) AND `id` BETWEEN 900000000 AND 999999999;
INSERT INTO `bot_guide_step` (`id`, `source`, `guide`, `faction`, `level_min`, `level_max`, `step_order`, `action`, `quest_id`,
    `objective_index`, `npc_id`, `npc_name`, `coord_frame`, `coord_map`, `floor`, `world_x`, `world_y`, `x`, `y`, `map_id`, `area_id`,
    `loc_source`, `loc_uimap`, `only_cond`, `bound`)
SELECT 900000000 + a.`id`, a.`source`, a.`guide`, a.`faction`, a.`level_min`, a.`level_max`, a.`step_order`, 'talk', a.`quest_id`,
    1, z.`npc_id`, z.`npc_name`, z.`coord_frame`, z.`coord_map`, z.`floor`, z.`world_x`, z.`world_y`, z.`x`, z.`y`, z.`map_id`, z.`area_id`,
    z.`loc_source`, z.`loc_uimap`, a.`only_cond`, 1
FROM `bot_guide_step` a
JOIN `bot_guide_step` z ON z.`id` = (SELECT MIN(m.`id`) FROM `bot_guide_step` m WHERE m.`source` = 'zygor' AND m.`npc_id` = 127718 AND m.`quest_id` = a.`quest_id` AND m.`action` = 'talk')
WHERE a.`source` = 'rxp' AND a.`quest_id` IN (48004, 48939, 49036) AND a.`action` = 'accept';

-- A Foe Unseen (86642): the rows count the traces found so far, so a trace found out of turn hides the row of another. Each row gets the trace that
-- stands at its point and that trace's own hidden objective, by its id.
UPDATE `bot_guide_step` SET `action` = 'objective', `npc_id` = NULL, `gameobject_id` = NULL, `objective_index` = 465045, `complete_cond` = NULL WHERE `quest_id` = 86642 AND `action` NOT IN ('accept', 'turnin') AND `world_y` BETWEEN -5579 AND -5576;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `gameobject_id` = 525307, `objective_index` = 461953, `complete_cond` = NULL WHERE `quest_id` = 86642 AND `action` NOT IN ('accept', 'turnin') AND `world_y` BETWEEN -5565 AND -5562;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 245219, `gameobject_id` = NULL, `objective_index` = 461955, `complete_cond` = NULL WHERE `quest_id` = 86642 AND `action` NOT IN ('accept', 'turnin') AND `world_y` BETWEEN -5790 AND -5787;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `gameobject_id` = 525293, `objective_index` = 461954, `complete_cond` = NULL WHERE `quest_id` = 86642 AND `action` NOT IN ('accept', 'turnin') AND `world_y` BETWEEN -5705 AND -5702;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `gameobject_id` = 526968, `objective_index` = 461942, `complete_cond` = NULL WHERE `quest_id` = 86642 AND `action` NOT IN ('accept', 'turnin') AND `world_y` BETWEEN -5822 AND -5818;

-- Event Horizon (92511): the RestedXP rows name the credit creatures, all at the southern beacon's point, and the ritual at a point without one; the Zygor
-- rows of two beacons name nothing. Each row gets its beacon and place.
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `gameobject_id` = 586801, `world_z` = NULL, `world_x` = 1087.7, `world_y` = -471.5 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 92511 AND `objective_index` = 1 AND `action` IN ('kill', 'objective', 'click');
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `gameobject_id` = 587773, `world_z` = NULL, `world_x` = 929.7, `world_y` = -676 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 92511 AND `objective_index` = 2 AND `action` IN ('kill', 'objective', 'click');
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `gameobject_id` = 587774, `world_z` = NULL, `world_x` = 681.5, `world_y` = -495.9 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 92511 AND `objective_index` = 3 AND `action` IN ('kill', 'objective', 'click');
UPDATE `bot_guide_step` SET `action` = 'objective', `npc_id` = NULL, `world_z` = NULL, `world_x` = 935.1, `world_y` = -498 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 92511 AND `objective_index` = 5 AND `action` IN ('kill', 'objective', 'click');
-- "Complete Your Training: The Final Test" (31944): the Master Hight beside the gong (66744) takes the challenge, not the one in the temple.
UPDATE `bot_guide_step` SET `npc_id` = 66744 WHERE `source` = 'rxp' AND `action` = 'talk' AND `gossip_option_id` = 41235 AND `npc_id` = 66260;
-- "Practice Makes Perfect: Master Cheng" (31844): Master Cheng at the training ground takes the challenge.
UPDATE `bot_guide_step` SET `npc_id` = IF(`action` = 'kill', 66180, 66256) WHERE `source` = 'zygor' AND `quest_id` = 31844 AND `objective_index` = 1 AND `npc_id` = 66260;
-- "Your Next Adventure" (90911): the giver's own option credits the choice, and nobody takes the quest in the guides, so each of these rows
-- gets a turn-in row behind it. The ids are the row's plus 900000000.
UPDATE `bot_guide_step` SET `action` = 'talk', `bound` = 1, `npc_name` = IF(`world_y` < -3000, 'Thrall', 'Lady Jaina Proudmoore'), `npc_id` = IF(`world_y` < -3000, 244715, 244714),
    `gossip_option_id` = IF(`world_y` < -3000, 133894, 133893), `world_z` = NULL, `world_x` = IF(`world_y` < -3000, `world_x`, -1569.8), `world_y` = IF(`world_y` < -3000, `world_y`, -1806.5)
WHERE `source` = 'rxp' AND `quest_id` = 90911 AND `objective_index` = 1 AND `npc_id` IN (244885, 244714, 244715);
DELETE FROM `bot_guide_step` WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 90911 AND `id` BETWEEN 900000000 AND 999999999;
INSERT INTO `bot_guide_step` (`id`, `source`, `guide`, `faction`, `level_min`, `level_max`, `step_order`, `action`, `quest_id`,
    `coord_frame`, `coord_map`, `floor`, `world_x`, `world_y`, `x`, `y`, `map_id`, `area_id`, `loc_source`, `loc_uimap`, `only_cond`)
SELECT 900000000 + a.`id`, a.`source`, a.`guide`, a.`faction`, a.`level_min`, a.`level_max`, a.`step_order`, 'turnin', a.`quest_id`,
    a.`coord_frame`, a.`coord_map`, a.`floor`, a.`world_x`, a.`world_y`, a.`x`, a.`y`, a.`map_id`, a.`area_id`, a.`loc_source`, a.`loc_uimap`, a.`only_cond`
FROM `bot_guide_step` a
WHERE a.`source` IN ('rxp', 'zygor') AND a.`quest_id` = 90911 AND a.`objective_index` = 1 AND a.`action` = 'talk';
-- "To Go'shek Farm" (90883): the ride is credited at the farm. "My Beautiful Pumpkins" (90885) and "Catapult Bombardment" (90895): the pumpkin
-- and the catapult are creatures the player clicks, as in the RestedXP rows.
UPDATE `bot_guide_step` SET `world_z` = NULL, `world_x` = -1522, `world_y` = -3089.2 WHERE `source` = 'zygor' AND `quest_id` = 90883 AND `objective_index` = 1 AND `action` = 'objective';
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = 244956, `npc_name` = 'Prized Pumpkin' WHERE `source` = 'zygor' AND `quest_id` = 90885 AND `objective_index` = 1 AND `action` = 'objective';
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = 249269, `npc_name` = 'Worn Catapult' WHERE `source` = 'zygor' AND `quest_id` = 90895 AND `objective_index` = 1 AND `action` = 'objective';
UPDATE `bot_guide_step` SET `action` = 'kill', `npc_id` = 249351, `npc_name` = 'Fightbot Version 11.2.7', `gameobject_id` = NULL WHERE `source` = 'zygor' AND `quest_id` = 92028 AND `objective_index` = 1 AND `action` = 'click';

-- Several turn-ins of one step share the step's "quest ready" condition (51368, 31835), which is false as soon as that quest is handed in, so
-- Hold Still (49394), The Bears and the Bees (49395) and 31840 were passed over with their objectives complete: each asks for its own quest.
DELETE FROM `bot_condition` WHERE `owner` = 'guide' AND `kind` = 'quest_ready' AND `cond_id` IN (3000049394, 3000049395, 3000031840);
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`) VALUES
('guide', 3000049394, 0, 'quest_ready', 49394),
('guide', 3000049395, 0, 'quest_ready', 49395),
('guide', 3000031840, 0, 'quest_ready', 31840);
UPDATE `bot_guide_step` b JOIN `bot_condition` c ON c.`owner` = 'guide' AND c.`cond_id` = b.`only_cond` AND c.`kind` = 'quest_ready'
    AND (b.`quest_id`, c.`arg1`) IN ((49394, 51368), (49395, 51368), (31840, 31835))
SET b.`only_cond` = 3000000000 + b.`quest_id`
WHERE b.`source` = 'rxp' AND b.`action` = 'turnin' AND b.`quest_id` IN (49394, 49395, 31840);

-- "Roughneck Riders" (49417): the Tether Shot row of the guide names no quest and stands out of sight of Greatfeather; it is the quest's
-- objective, at the northern of his places.
UPDATE `bot_guide_step` SET `quest_id` = 49417, `objective_index` = 1, `bound` = 1, `world_z` = NULL, `world_x` = 1385, `world_y` = 1402 WHERE `source` = 'rxp' AND `action` = 'use' AND `item_id` = 153679 AND `step_order` = 236;

-- Rows that name a credit marker nobody can meet: the object or the creature the player clicks (Kun-Lai Summit, Tiragarde Sound).
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 59408, `npc_name` = 'Dead Packer' WHERE `source` = 'rxp' AND `quest_id` = 30600 AND `objective_index` = 1 AND `npc_id` IS NULL;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 211686 WHERE `source` = 'rxp' AND `quest_id` = 30610 AND `objective_index` = 1 AND `npc_id` = 60120;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 211456 WHERE `source` = 'rxp' AND `quest_id` = 30743 AND `objective_index` = 1 AND `npc_id` = 60531;
UPDATE `bot_guide_step` SET `action` = 'click', `item_id` = NULL, `gameobject_id` = 211454 WHERE `source` = 'rxp' AND `quest_id` = 30744 AND `objective_index` = 1 AND `item_id` = 81054;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 211968 WHERE `source` = 'rxp' AND `quest_id` = 30800 AND `objective_index` = 2 AND `npc_id` = 61803;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 276262 WHERE `source` = 'rxp' AND `quest_id` = 48196 AND `objective_index` = 4 AND `npc_id` = 127091;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 126675, `npc_name` = 'Hera Copeland' WHERE `source` = 'rxp' AND `quest_id` = 48540 AND `objective_index` = 1 AND `npc_id` = 128842;
-- The barrels' (80528) own rows name the rig each is for. The Image of Lorewalker Cho stands at each of its places: the Tongue of Ba-Shon that calls it is not needed to talk to it.
DELETE p FROM `bot_guide_step_point` p JOIN `bot_guide_step` s ON s.`id` = p.`step_id`
WHERE s.`source` = 'rxp' AND s.`action` = 'use' AND s.`quest_id` IS NULL AND s.`item_id` IN (80528, 81712);
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `action` = 'use' AND `quest_id` IS NULL AND `item_id` IN (80528, 81712);
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 211023 WHERE `source` = 'rxp' AND `quest_id` = 30581 AND `objective_index` = 2 AND `npc_id` = 59645;
-- An oil rig is destroyed with a barrel set down beside it; the row at the barrels' own place waits for that.
UPDATE `bot_guide_step` SET `action` = 'objective', `npc_id` = NULL, `npc_name` = NULL WHERE `source` = 'rxp' AND `quest_id` = 30651 AND `npc_id` IN (60096, 60098) AND `world_x` > 2305;
UPDATE `bot_guide_step` SET `action` = 'use', `npc_id` = NULL, `npc_name` = NULL, `item_id` = 80528 WHERE `source` = 'rxp' AND `quest_id` = 30651 AND `npc_id` IN (60096, 60098, 60099);
UPDATE `bot_guide_step` SET `action` = 'objective', `npc_id` = NULL, `npc_name` = NULL, `world_z` = NULL, `world_x` = 2788.3, `world_y` = 1605.9 WHERE `source` = 'rxp' AND `quest_id` = 30592 AND `npc_id` IN (59526, 59527, 59593);
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 211594 WHERE `source` = 'rxp' AND `quest_id` = 30801 AND `objective_index` = 1 AND `npc_id` = 61316;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 211545 WHERE `source` = 'rxp' AND `quest_id` = 30820 AND `objective_index` = 1 AND `npc_id` = 60883;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 282438 WHERE `source` = 'rxp' AND `quest_id` = 48793 AND `npc_id` = 128392;
UPDATE `bot_guide_step` SET `npc_id` = 61808, `npc_name` = 'Shado-Master Zhiyao' WHERE `source` = 'rxp' AND `quest_id` = 30715 AND `objective_index` = 1 AND `npc_id` = 61871;
UPDATE `bot_guide_step` SET `npc_id` = 61806, `npc_name` = 'Liu of the Thousand Blows' WHERE `source` = 'rxp' AND `quest_id` = 30715 AND `objective_index` = 2 AND `npc_id` = 61870;
UPDATE `bot_guide_step` SET `npc_id` = 61810, `npc_name` = 'Shiya Boldblade' WHERE `source` = 'rxp' AND `quest_id` = 30715 AND `objective_index` = 3 AND `npc_id` = 61872;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 212903 WHERE `source` = 'rxp' AND `quest_id` = 30683 AND `objective_index` = 1 AND `npc_id` = 60765;
-- "Comin' Round the Mountain" (30487): the second objective is a place to come to.
UPDATE `bot_guide_step` SET `action` = 'objective', `item_id` = NULL WHERE `source` = 'rxp' AND `quest_id` = 30487 AND `objective_index` = 2 AND `action` IN ('use', 'cast');

-- "Interrogation" (90552): the guides' line for the bar names nobody. The row stands for one hidden part of the bar, by its id; seven of its
-- options fill the bar.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 246414, `objective_index` = 463514, `gossip_option_id` = 102464142, `bound` = 1 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 90552 AND `objective_index` IN (2, 463514);

-- "Reenact the Crime" (88977): a talk with the Frozen Moment that stands at the row's point.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = IF(`world_y` < -3700, 240411, IF(`world_y` < -3620, 240947, 240948)), `npc_name` = 'Magister Meledor'
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 88977 AND `objective_index` = 2 AND `action` = 'kill' AND `npc_id` = 240526;
-- "Flowers for Amalthea" (92025): each of the four candles is lit by a click; the circle and the ritual are watched.
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 580119, `npc_ids` = '580119,581638,581639,581640'
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 92025 AND `objective_index` = 2 AND (`npc_id` = 253186 OR `gameobject_id` = 581640);
UPDATE `bot_guide_step` SET `action` = 'objective', `npc_id` = NULL, `npc_name` = NULL
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 92025 AND `objective_index` IN (3, 4) AND `npc_id` IN (253174, 253441);
-- 92451: the cheers and the jump are credited at the place, with the button the script gives there.
UPDATE `bot_guide_step` SET `action` = 'objective', `npc_id` = NULL, `npc_name` = NULL, `event_trigger` = NULL, `event_trigger_id` = NULL,
    `event_hold_ms` = NULL, `event_hold_src` = NULL, `event_end` = NULL, `event_ref` = NULL
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 92451 AND `npc_id` IN (255896, 253807, 253810);

-- "Murder Row: Loose Lips" (90818): each of the three places gives its own hidden objective and one of the three counts, so a row at one
-- place works on that place's objective (named by its id) and not on the count: a bot that has two other places still goes to this one.
UPDATE `bot_guide_step` SET `action` = 'objective', `objective_index` = 461878, `complete_cond` = NULL, `npc_id` = 244997, `npc_name` = NULL, `npc_ids` = NULL
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 90818 AND `action` IN ('kill', 'objective') AND `objective_index` IN (1, 461878, 461879, 461880) AND `world_x` BETWEEN 8580 AND 8590;
UPDATE `bot_guide_step` SET `action` = 'objective', `objective_index` = 461879, `complete_cond` = NULL, `npc_id` = 244998, `npc_name` = NULL, `npc_ids` = NULL
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 90818 AND `action` IN ('kill', 'objective') AND `objective_index` IN (1, 461878, 461879, 461880) AND `world_x` BETWEEN 8635 AND 8643;
UPDATE `bot_guide_step` SET `action` = 'objective', `objective_index` = 461880, `complete_cond` = NULL, `npc_id` = 244999, `npc_name` = NULL, `npc_ids` = NULL
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 90818 AND `action` IN ('kill', 'objective') AND `objective_index` IN (1, 461878, 461879, 461880) AND `world_x` BETWEEN 8700 AND 8710;

-- "There Can Be Only One" (92167): the suit gives the first objective, the Deepfin Tribute at the shrine the second.
UPDATE `bot_guide_step` SET `action` = 'click', `item_id` = NULL, `gameobject_id` = 617683, `world_z` = NULL, `world_x` = 4741, `world_y` = -8781, `sticky` = 0
WHERE `source` = 'rxp' AND `quest_id` = 92167 AND `action` = 'use' AND `objective_index` = 2;
UPDATE `bot_guide_step` SET `objective_index` = 1 WHERE `source` = 'zygor' AND `quest_id` = 92167 AND `action` = 'use' AND `objective_index` = 3;

-- The suit is put on beside the shrine: the way there from the guide's point runs over a seabed without navmesh.
UPDATE `bot_guide_step` SET `world_z` = NULL, `world_x` = 4741, `world_y` = -8781
WHERE `source` = 'rxp' AND `quest_id` = 92167 AND `action` IN ('use', 'kill') AND `objective_index` IN (1, 3);

-- "Mushrooming Confidence" (92618): Tuktuk's talk gives the feelings, and his return follows the last answer by itself.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 247252, `npc_name` = 'Tuktuk', `npc_ids` = NULL, `bound` = 1
WHERE `source` = 'rxp' AND `quest_id` = 92618 AND `action` = 'kill' AND `objective_index` = 2;
UPDATE `bot_guide_step` SET `action` = 'objective', `npc_id` = NULL, `npc_name` = NULL, `npc_ids` = NULL, `gossip_option_id` = NULL, `gossip_option_text` = NULL,
  `bound` = 0
WHERE `source` = 'rxp' AND `quest_id` = 92618 AND `action` = 'kill' AND `objective_index` = 3;

-- "The War of Light and Shadow" (88696 to 88705), a level 90 campaign: rows that name a credit marker, or nothing, get the creature or the object the player clicks.
UPDATE `bot_guide_step` SET `action` = 'click', `bound` = 1, `objective_index` = 1, `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 555560 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 88696 AND `action` IN ('objective', 'kill', 'click');
-- The Void Scryer: a click for each view; the casts and the ways out of the vehicle between them have no counterpart.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 239828, `npc_name` = 'Magister Umbric', `gossip_option_id` = 133258, `bound` = 1 WHERE `source` = 'rxp' AND `quest_id` = 88697 AND `objective_index` = 1 AND `action` = 'kill';
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 242727, `npc_name` = 'Void Scryer', `bound` = 1, `map_id` = 2771, `world_z` = NULL, `world_x` = 1371.5, `world_y` = 190.5 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 88697 AND `objective_index` BETWEEN 2 AND 5 AND `action` IN ('kill', 'objective');
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `guide` LIKE '%a) Foothold%' AND `action` = 'cast' AND `quest_id` IS NULL AND `spell_id` IN (1231305, 1242709, 1246639, 1247229);
DELETE FROM `bot_guide_step` WHERE `source` = 'rxp' AND `guide` LIKE '%a) Foothold%' AND `action` = 'talk' AND `quest_id` IS NULL AND `npc_id` IS NULL AND `gossip_option_id` = 133258;
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = ELT(`objective_index`, 8388699, 8388700, 8388701, 638301) WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 88699 AND `objective_index` BETWEEN 1 AND 4 AND `action` IN ('kill', 'objective');
-- The parked Assault Warframe is clicked for the ride, and the bar is filled from the air over the ramparts.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 247506, `npc_name` = 'Assault Warframe', `npc_ids` = NULL, `in_vehicle` = 1, `bound` = 1 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 88700 AND `objective_index` = 1 AND `action` IN ('kill', 'talk');
UPDATE `bot_guide_step` SET `world_z` = NULL, `world_x` = 1692.1, `world_y` = -249.9 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 88700 AND `objective_index` = 2 AND `action` = 'objective';
-- The scout's option starts the waves; the kill row beside it names their creatures.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 239903, `npc_name` = 'Vanguard Scout' WHERE `source` = 'rxp' AND `quest_id` = 88702 AND `npc_id` = 239783 AND `npc_name` = 'Relentless Ultradon';
UPDATE `bot_guide_step` SET `npc_id` = 243132, `npc_ids` = '243132,235637,243145' WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 88702 AND `action` = 'kill';
UPDATE `bot_guide_step` SET `npc_name` = 'Vanguard Scout', `gossip_option_id` = 102399030 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 88702 AND `action` = 'talk' AND `npc_id` = 239903;
UPDATE `bot_guide_step` SET `event_trigger` = NULL, `event_trigger_id` = NULL, `world_z` = NULL, `world_x` = 1445, `world_y` = -95 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` IN (88701, 88702) AND `objective_index` = 1;
-- The accept behind the turn-in of 90777 shares its condition, which is false once 90777 is handed in.
UPDATE `bot_guide_step` a JOIN `bot_guide_step` b ON b.`source` = a.`source` AND b.`guide` = a.`guide` AND b.`step_order` = a.`step_order` AND b.`action` = 'turnin' AND b.`quest_id` = 90777
SET a.`only_cond` = NULL WHERE a.`source` = 'rxp' AND a.`quest_id` = 88696 AND a.`action` = 'accept';
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 240264, `npc_name` = 'Voidstalker', `bound` = 1 WHERE `source` = 'rxp' AND `quest_id` = 88703 AND `action` = 'kill' AND `npc_id` = 247225;
UPDATE `bot_guide_step` SET `action` = 'talk' WHERE `source` = 'rxp' AND `quest_id` = 88704 AND `action` = 'kill' AND `npc_id` IN (243683, 243733);
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 536313 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 88704 AND `objective_index` = 3 AND `action` IN ('kill', 'objective');
UPDATE `bot_guide_step` SET `action` = 'objective', `npc_id` = NULL, `npc_name` = NULL, `world_z` = NULL, `world_x` = 1299.3, `world_y` = -812 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 88704 AND `objective_index` = 4 AND `action` IN ('kill', 'objective');
UPDATE `bot_guide_step` SET `npc_id` = 248926, `npc_name` = 'Voidstalker' WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 88704 AND `objective_index` = 5 AND `action` = 'kill';
UPDATE `bot_guide_step` SET `action` = 'click', `npc_id` = NULL, `npc_name` = NULL, `gameobject_id` = 8388704 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 88704 AND `objective_index` = 6 AND `action` IN ('kill', 'objective');
UPDATE `bot_guide_step` SET `action` = 'talk' WHERE `source` = 'rxp' AND `quest_id` = 88705 AND `action` = 'kill' AND `npc_id` = 243886;
UPDATE `bot_guide_step` SET `action` = 'objective', `npc_id` = NULL, `npc_name` = NULL, `world_z` = NULL, `world_x` = 1225.4, `world_y` = -911 WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 88705 AND `objective_index` = 2 AND `action` IN ('kill', 'objective');

-- "It's Probably Nothing" (79728): the buttons of the Titan Orb's dialogue give the credit; the row names the credit marker.
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 217863, `npc_name` = 'Titan Orb', `gossip_option_id` = 121100, `bound` = 1
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 79728 AND `objective_index` = 1 AND `action` IN ('kill', 'talk');

-- "Break and Enter" (89206): the fel ward is on the house's entrance floor; the point's lowest floor is the cellar behind the ward.
UPDATE `bot_guide_step` SET `world_z` = 6.3
WHERE `source` IN ('rxp', 'zygor') AND `quest_id` = 89206 AND `objective_index` = 1 AND `action` IN ('kill', 'objective');
