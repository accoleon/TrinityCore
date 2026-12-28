-- "Unlimited" (91341): the Void Tears 247110 of the Lair of Predaxas fill the bar "Void Power collected" (15 percent each, seven of
-- them), and the full bar gives the Filled Reliquary of Darkness 247854, which the quest's hidden item objective wants. A tear is used
-- by a click, credits the player and closes. The places (beside the lair's own creatures, on their floor), the respawn of 60 s and the
-- click by gossip are estimates. The Shadow Essences 246687 and 247094, the bar's other optional sources, have no spawn. Lucia Nightbreaker
-- 239720 waits a second time on the lowest floor, where the addon has the quest turned in; her exact place and her respawn are estimates.
DELETE FROM `creature` WHERE `guid` BETWEEN 99579600 AND 99579612;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99579600, 247110, 2771, 317.7, -79.3, -540, 0, 60),
(99579601, 247110, 2771, 280, -20, -545.7, 0, 60),
(99579602, 247110, 2771, 301.7, -62.1, -531.9, 0, 60),
(99579603, 247110, 2771, 327.5, -64, -534.2, 0, 60),
(99579604, 247110, 2771, 431.7, 25, -372, 0, 60),
(99579605, 247110, 2771, 302, -35, -420.7, 0, 60),
(99579606, 247110, 2771, 418, -55.5, -371.1, 0, 60),
(99579607, 247110, 2771, 363.9, -55.5, -418.8, 0, 60),
(99579608, 247110, 2771, 234.3, -75.8, -398.6, 0, 60),
(99579609, 247110, 2771, 350.3, -157.2, -415.2, 0, 60),
(99579610, 247110, 2771, 342.8, -20.8, -416.7, 0, 60),
(99579611, 247110, 2771, 336.8, -157.2, -414.8, 0, 60),
(99579612, 239720, 2771, 318, -54, -539.7, 4.7, 120);

UPDATE `creature_template` SET `faction` = 35, `npcflag` = 1, `AIName` = 'SmartAI' WHERE `entry` = 247110;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 1 AND `SourceEntry` = 247110;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 247110, 0, 0, 47, 0, 91341, 8, 0, '', 'Void Tear - Gossip Hello while quest 91341 is incomplete');

DELETE FROM `quest_template_addon` WHERE `ID` = 91341;
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(91341, 'SmartQuest');

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((91341, 5), (247110, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(91341, 5, 0, 0, 48, 462569, 56, 247854, 1, 7, 'Unlimited - On seven Void Tears - Add the Filled Reliquary of Darkness'),
(247110, 0, 0, 1, 64, 0, 33, 247110, 0, 7, 'Void Tear - On Gossip Hello - Credit Void Tear'),
(247110, 0, 1, 2, 61, 0, 72, 0, 0, 7, 'Void Tear - Linked - Close Gossip'),
(247110, 0, 2, 0, 61, 0, 41, 500, 0, 1, 'Void Tear - Linked - Despawn');
