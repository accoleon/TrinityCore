-- Feeding the Buds (92865): the Feed button (the client's override aura 1262731) appears in Har'athir once the buds are
-- collected, and goes with the area or the finished quest. Its spell 1262701 is aimed at the ground and reaches the hydra
-- budlings; their scripts, in bots_2_data_midnight_quest_talks.sql, credit the feeder.

DELETE FROM `spell_area` WHERE `spell`=1262731;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `aura_spell`, `racemask`, `gender`, `quest_start_status`) VALUES
(1262731, 15917, 92865, 0, 0, 2, 8);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=1262731;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=1262701;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(17, 0, 1262731, 0, 0, 48, 0, 465723, 0, 4, 0, '', 'Feed button - the Chloroceros Buds are collected'),
(13, 1, 1262701, 0, 0, 31, 0, 3, 253313, 0, 0, '', 'Feed - reaches Grumpy'),
(13, 1, 1262701, 0, 1, 31, 0, 3, 254620, 0, 0, '', 'Feed - reaches F\'liks'),
(13, 1, 1262701, 0, 2, 31, 0, 3, 254621, 0, 0, '', 'Feed - reaches T\'omm'),
(13, 1, 1262701, 0, 3, 31, 0, 3, 254622, 0, 0, '', 'Feed - reaches N\'ala');

-- Collected inside the village, the last bud brings the button at once.
DELETE FROM `quest_template_addon` WHERE `ID`=92865;
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(92865, 'SmartQuest');

DELETE FROM `smart_scripts` WHERE `entryorguid`=92865 AND `source_type`=5;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(92865, 5, 0, 0, 48, 0, 465723, 0, 134, 1262731, 2, 0, 7, 0, 0, 'Feeding the Buds - Buds collected - Give the Feed button');
