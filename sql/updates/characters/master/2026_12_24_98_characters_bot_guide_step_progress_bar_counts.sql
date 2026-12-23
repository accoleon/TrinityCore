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
