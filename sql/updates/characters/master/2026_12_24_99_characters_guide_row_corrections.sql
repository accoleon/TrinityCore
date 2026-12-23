-- "Stay a While" (70132): the talk with Veritistrasz whose option is 63862 credits the quest's second objective. A guide
-- that has a row of its own for that objective keeps its rows. A RestedXP row names the first objective's credit entry
-- 198729 as a kill; it becomes the talk with Veritistrasz (194076) that the option belongs to.
UPDATE `bot_guide_step` s
LEFT JOIN (SELECT DISTINCT `guide` FROM `bot_guide_step` WHERE `quest_id` = 70132 AND `action` = 'talk' AND `objective_index` = 2 AND `gossip_option_id` IS NULL) other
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
DELETE FROM `bot_guide_step` WHERE `quest_id` = 68798 AND `action` = 'talk' AND `objective_index` = 3 AND `npc_id` = 193364;
UPDATE `bot_guide_step` SET `action` = 'talk', `npc_id` = 193411, `objective_index` = 3, `complete_cond` = 319167198
WHERE `quest_id` = 68798 AND ((`action` = 'kill' AND `objective_index` = 3) OR (`action` = 'talk' AND `objective_index` IN (4, 5)));

-- The rows of quest objectives the current client data no longer has (world 2026_12_26_17), and the number of the ones left.
DELETE FROM `bot_guide_step` WHERE (`quest_id` = 38907 AND `action` = 'kill' AND `npc_id` = 96813)
    OR (`quest_id` = 40593 AND `action` = 'click' AND `objective_index` = 4)
    OR (`quest_id` = 45079 AND `action` = 'kill' AND `npc_id` = 116035)
    OR (`quest_id` = 59873 AND `action` = 'collect' AND `objective_index` = 3)
    OR (`quest_id` = 66112 AND `action` IN ('collect', 'kill') AND `objective_index` = 2)
    OR (`quest_id` = 66684 AND `action` = 'kill' AND `npc_id` = 193482)
    OR (`quest_id` = 74521 AND `action` = 'talk' AND `objective_index` = 2)
    OR (`quest_id` = 75643 AND `action` = 'talk' AND `npc_id` IN (204254, 202468))
    OR (`quest_id` = 77283 AND `action` = 'talk' AND `npc_id` IN (208143, 211328))
    OR (`quest_id` IN (91026, 91030, 91031) AND `action` IN ('collect', 'kill') AND `objective_index` = 1);
UPDATE `bot_guide_step` SET `objective_index` = 1 WHERE `quest_id` IN (91026, 91030, 91031) AND `action` = 'objective' AND `objective_index` = 2;
UPDATE `bot_guide_step` SET `objective_index` = 1 WHERE `quest_id` = 38907 AND `action` = 'kill' AND `npc_id` = 106244;
UPDATE `bot_guide_step` SET `objective_index` = 1 WHERE `quest_id` = 45079 AND `action` = 'kill' AND `npc_id` = 122490;
UPDATE `bot_guide_step` SET `objective_index` = 2 WHERE `quest_id` = 45079 AND `action` = 'kill' AND `npc_id` = 122491;
UPDATE `bot_guide_step` SET `objective_index` = 1, `complete_cond` = 771731218
WHERE `quest_id` = 75643 AND `action` = 'talk' AND `npc_id` = 202467;
DELETE p FROM `bot_guide_step_point` p LEFT JOIN `bot_guide_step` s ON s.`id` = p.`step_id` WHERE s.`id` IS NULL;
