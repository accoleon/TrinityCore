-- A Bulwark Remade (86833) and The Arcantina (86903): Arator's talks at the forge, and the Arcantina (map 2195) - the key's way in, the round of
-- drinks, the talk and the portal back to Silvermoon City.
-- Points: the guides' and the quests'. Estimates: the reforging counts with the talk that starts it (the objects around the forge are not
-- clicked), the height of the mugs, the reach of the credits.
UPDATE `creature_template` SET `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (237510, 253988);
UPDATE `creature_template` SET `faction`=35 WHERE `entry`=237510;
UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=237502;
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (237510, 253988, 237502);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(237510, 10237510),
(253988, 10253988),
(237502, 10237502);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (10237510, 10253988, 10237502);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10237510, 16777215),
(10253988, 16777215),
(10237502, 16777215);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10237510, 10253988, 10237502);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `Flags`) VALUES
(10237510, 133121, 0, 0, 'I\'m ready!', 1),
(10237510, 136359, 1, 0, '<Ask Arator how he is.>', 1),
(10253988, 134861, 0, 0, 'What are you going to do with the shield?', 1),
(10237502, 134861, 0, 0, 'What are you going to do with the shield?', 1);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (10237510, 10253988, 10237502);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(15, 10237510, 0, 0, 0, 47, 0, 86833, 8, 0, 0, '', 'Arator - option while the quest is in progress'),
(15, 10237510, 0, 0, 0, 48, 0, 460987, 0, 0, 0, '', 'Arator - option while its objective is open'),
(15, 10237510, 1, 0, 0, 47, 0, 86833, 8, 0, 0, '', 'Arator - option while the quest is in progress'),
(15, 10237510, 1, 0, 0, 48, 0, 460987, 0, 1, 0, '', 'Arator - option while its objective is open'),
(15, 10237510, 1, 0, 0, 48, 0, 464352, 0, 0, 0, '', 'Arator - option while its objective is open'),
(15, 10253988, 0, 0, 0, 47, 0, 86903, 8, 0, 0, '', 'Arator - option while the quest is in progress'),
(15, 10253988, 0, 0, 0, 48, 0, 465749, 0, 4, 0, '', 'Arator - option while its objective is open'),
(15, 10253988, 0, 0, 0, 48, 0, 464366, 0, 0, 0, '', 'Arator - option while its objective is open'),
(15, 10237502, 0, 0, 0, 47, 0, 86903, 8, 0, 0, '', 'Arator - option while the quest is in progress'),
(15, 10237502, 0, 0, 0, 48, 0, 465749, 0, 4, 0, '', 'Arator - option while its objective is open'),
(15, 10237502, 0, 0, 0, 48, 0, 464366, 0, 0, 0, '', 'Arator - option while its objective is open');
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (237510, 253988, 237502);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(237510, 0, 0, 1, 62, 10237510, 0, 0, 0, 0, 72, 0, 0, 7, 'Arator - On option - Close gossip'),
(237510, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 237510, 0, 7, 'Arator - Linked - Credit'),
(237510, 0, 2, 0, 61, 0, 0, 0, 0, 0, 33, 253088, 0, 7, 'Arator - Linked - Credit'),
(237510, 0, 3, 4, 62, 10237510, 1, 0, 0, 0, 72, 0, 0, 7, 'Arator - On option - Close gossip'),
(237510, 0, 4, 5, 61, 0, 0, 0, 0, 0, 33, 260118, 0, 7, 'Arator - Linked - Credit'),
(237510, 0, 5, 0, 61, 0, 0, 0, 0, 0, 33, 250252, 0, 7, 'Arator - Linked - Credit'),
(253988, 0, 0, 1, 62, 10253988, 0, 0, 0, 0, 72, 0, 0, 7, 'Arator - On option - Close gossip'),
(253988, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 253391, 0, 7, 'Arator - Linked - Credit'),
(237502, 0, 0, 1, 62, 10237502, 0, 0, 0, 0, 72, 0, 0, 7, 'Arator - On option - Close gossip'),
(237502, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 253391, 0, 7, 'Arator - Linked - Credit');

-- The key (1258080) and the portal (584668, 1259200). The key's own credit is an effect the core does not run, so the arrival counts it.
DELETE FROM `spell_script_names` WHERE `spell_id`=1258081;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (1258081, 'spell_item_key_to_the_arcantina');
DELETE FROM `spell_target_position` WHERE `ID` IN (1258080, 1259200);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1258080, 1, 0, 2195, 10, 54, 1.8, 0),
(1259200, 0, 0, 0, 8449.3, -4917, 54.3, 0.6);

DELETE FROM `creature` WHERE `guid` BETWEEN 99988070 AND 99988072;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99988070, 248517, 2195, 12, 54, 1.8, 0, 30),
(99988071, 250262, 2195, 36, 54, 0.1, 0, 30),
(99988072, 250495, 2195, 28, 35.9, -0.5, 1.5, 120);

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128, `AIName`='SmartAI' WHERE `entry` IN (248517, 250262);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (248517, 250262);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(248517, 0, 0, 0, 10, 2, 60, 0, 0, 1, 33, 248517, 0, 7, 'Player within 60 yd - Credit the arrival in the Arcantina'),
(250262, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 250262, 0, 7, 'Player within 15 yd - Credit the approach with the drinks');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry` IN (248517, 250262);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 248517, 0, 0, 47, 0, 86903, 8, 0, 0, '', '248517 credits by approach - quest 86903 in progress'),
(22, 1, 248517, 0, 0, 48, 0, 460988, 0, 0, 0, '', '248517 credits by approach - quest 86903 in progress'),
(22, 1, 250262, 0, 0, 47, 0, 86903, 8, 0, 0, '', '250262 credits by approach - quest 86903 in progress'),
(22, 1, 250262, 0, 0, 48, 0, 464364, 0, 1, 0, '', '250262 credits by approach - once the round is bought'),
(22, 1, 250262, 0, 0, 48, 0, 464365, 0, 0, 0, '', '250262 credits by approach - quest 86903 in progress');

UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry`=250495;
DELETE FROM `npc_vendor` WHERE `entry`=250495 AND `item`=254838;
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`, `type`) VALUES
(250495, 1, 254838, 0, 0, 0, 1);

UPDATE `gameobject_template` SET `Data1`=86903 WHERE `entry`=584421;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99936100 AND 99936106;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99936100, 584421, 2195, 34.9, 52, 0.8, 0, 0, 1, 10, 255, 1),
(99936101, 584421, 2195, 37.1, 52.1, 0.8, 0, 0, 1, 10, 255, 1),
(99936102, 584421, 2195, 37.1, 55.9, 0.8, 0, 0, 1, 10, 255, 1),
(99936103, 584421, 2195, 34.9, 55.9, 0.8, 0, 0, 1, 10, 255, 1),
(99936104, 584421, 2195, 36, 54, 0.8, 0, 0, 1, 10, 255, 1),
(99936106, 584668, 2195, 5.2, 54, 1.4, 0, 0, 1, 10, 255, 1);
