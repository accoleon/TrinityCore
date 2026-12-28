-- Ohn'ahran Plains, The Calm Before the Storm 66222 (Khansguard Jebotai 187787): Jebotai's orders are given to four people of
-- Teerakai by their gossip option, which credits the objective's kill credit creature. The option is offered while its
-- objective is open.
-- Source: Zygor and RestedXP name the option ids (87457 Agura, 54937 Gensai, 56252 Hojin, 55139 Khenyug); the menus and their
-- options are in bots_2_data_dragon_isles_lorewalker_npc_services.sql.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (188337, 189593, 189594, 190585);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (188337, 189593, 189594, 190585);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(188337, 0, 0, 1, 62, 28116, 1, 72, 0, 7, 'Herbalist Agura - On gossip option 1 selected - close gossip'),
(188337, 0, 1, 0, 61, 0, 0, 33, 190166, 7, 'Herbalist Agura - Linked - credit 190166 (66222)'),
(189593, 0, 0, 1, 62, 28112, 0, 72, 0, 7, 'Quartermaster Gensai - On gossip option 0 selected - close gossip'),
(189593, 0, 1, 0, 61, 0, 0, 33, 190167, 7, 'Quartermaster Gensai - Linked - credit 190167 (66222)'),
(189594, 0, 0, 1, 62, 28099, 0, 72, 0, 7, 'Scout Khenyug - On gossip option 0 selected - close gossip'),
(189594, 0, 1, 0, 61, 0, 0, 33, 190169, 7, 'Scout Khenyug - Linked - credit 190169 (66222)'),
(190585, 0, 0, 1, 62, 28178, 0, 72, 0, 7, 'Khansguard Hojin - On gossip option 0 selected - close gossip'),
(190585, 0, 1, 0, 61, 0, 0, 33, 190168, 7, 'Khansguard Hojin - Linked - credit 190168 (66222)');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (28099, 28112, 28116, 28178);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 28099, 0, 0, 0, 48, 0, 424122, 0, 0, '', 'Scout Khenyug - option while objective 424122 of 66222 is open'),
(15, 28112, 0, 0, 0, 48, 0, 424114, 0, 0, '', 'Quartermaster Gensai - option while objective 424114 of 66222 is open'),
(15, 28116, 1, 0, 0, 48, 0, 424113, 0, 0, '', 'Herbalist Agura - option while objective 424113 of 66222 is open'),
(15, 28178, 0, 0, 0, 48, 0, 424123, 0, 0, '', 'Khansguard Hojin - option while objective 424123 of 66222 is open');
