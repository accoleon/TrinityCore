-- Zul'Aman campaign: Seer or Sear (86664), Face in the Fire (86665), Light Indiscriminate (86686) and Blade Shattered (86692).
-- The second Manifestation, that of Zul'jan, stands at its shrine as the first does. The player touches the Coalesced Fire in the temple
-- of Jan'alai, which calls the Manifestation of Zul'jarra; the fire calls no second one while one is near.
-- Injured Amani Warriors are healed by using them. Zul'jarra's option before the arena counts as her talk, and Mor'duun is fought in the arena.
-- Estimates: the option's text, the places of the wounded and of Mor'duun, and the return times.

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`) IN ((15, 10240034, 0, 0), (18, 240916, 1226693, 0), (22, 1, 240843, 0));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(18, 240916, 1226693, 0, 0, 47, 0, 86665, 8, 0, 'Coalesced Fire - touched only on quest 86665'),
(22, 1, 240843, 0, 0, 47, 0, 86686, 8, 0, 'Injured Amani Warrior - healed only on quest 86686'),
(15, 10240034, 0, 0, 0, 47, 0, 86692, 8, 0, 'Zul\'jarra shows option 0 while quest 86692 is incomplete');

DELETE FROM `creature` WHERE `guid` IN (99864050, 99864051, 99864052, 99864053, 99864054, 99864055, 99864056, 99864057, 99864058, 99864059, 99864060, 99864061, 99864062, 99864063, 99864064);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99864050, 245365, 7192.6, -8380.0, 139.2, 0, 60),
(99864051, 240916, 7214.7, -8574.0, 145.5, 0, 30),
(99864052, 241301, 3671.0, -5516.0, 473.2, 4.71, 120),
(99864053, 240843, 3699.7, -6136.0, 405.2, 0, 30),
(99864054, 240843, 3707, -6127, 405.2, 0, 30),
(99864055, 240843, 3712, -6126, 405.2, 0, 30),
(99864056, 240843, 3690, -6130, 405.2, 0, 30),
(99864057, 240843, 3652, -6123, 405.2, 0, 30),
(99864058, 240843, 3658, -6123, 405.2, 0, 30),
(99864059, 240843, 3648, -6124, 405.2, 0, 30),
(99864060, 240843, 3770, -6073, 405.2, 0, 30),
(99864061, 240843, 3773, -6079, 405.2, 0, 30),
(99864062, 240843, 3795, -5978, 405.2, 0, 30),
(99864063, 240843, 3801, -5987, 405.2, 0, 30),
(99864064, 240843, 3790, -5970, 405.2, 0, 30);

UPDATE `creature_template` SET `npcflag`=16777216, `AIName`='SmartAI' WHERE `entry` IN (240916);
UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (240843);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (240916);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(240916, 1226693, 1, 0);

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((240843, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(240843, 0, 0, 1, 64, 0, 0, 0, 0, 0, 72, 0, 0, 7, 'Injured Amani Warrior - On use - Close gossip'),
(240843, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 259720, 0, 7, 'Injured Amani Warrior - On link - Credit of the healed warrior'),
(240843, 0, 2, 0, 61, 0, 0, 0, 0, 0, 41, 1000, 0, 1, 'Injured Amani Warrior - On link - Despawn');
DELETE FROM `smart_scripts` WHERE `entryorguid`=240916 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(240916, 0, 0, 0, 73, 12, 236171, 4, 60000, 1, 8, 7222, -8566, 144.8, 3.9, 'Coalesced Fire - On spell click - Summon the Manifestation of Zul\'jarra');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=240916 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 240916, 0, 0, 29, 1, 236171, 40, 0, 1, 'Coalesced Fire - Summons while no Manifestation of Zul\'jarra is near');

UPDATE `creature_template` SET `faction`=14 WHERE `entry` IN (236171, 245365);
UPDATE `creature_template` SET `faction`=14, `KillCredit1`=254072 WHERE `entry`=241301;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3321 WHERE `Entry` IN (236171, 241301, 245365) AND `DifficultyID`=0;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=240034;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(240034, 10240034);

DELETE FROM `gossip_menu` WHERE `MenuID`=10240034;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10240034, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=10240034;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(10240034, 135208, 0, 'I am ready.', 1);
