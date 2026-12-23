-- Ethereum Refinery (Voidstorm): First, The Shells (86530), Work Disruption (86531), A Cracked Holokey (86528),
-- Network Insecurity (86537) and Second, The Fuel (86538).

-- The givers. 235713 stands deeper in the refinery and takes First, The Shells back; the overlook's Lothraxion gives it.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 3, `AIName` = 'SmartAI' WHERE `entry` = 235394;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (235389, 235717);
DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN ((235713, 86530), (235717, 86539));
DELETE FROM `gameobject_queststarter` WHERE `id` = 504349 AND `quest` = 86528;
INSERT INTO `gameobject_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES (504349, 86528, 0);

-- The storyline's order (QuestLineXQuest of The Night's Veil; the links as the quest addons show them): the three quests of the
-- outer refinery open both quests of its depths, and those open A Naaru!.
DELETE FROM `quest_template_addon` WHERE `ID` IN (86528, 86530, 86531, 86537, 86538, 86539);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`) VALUES
(86528, 86536, 0, -86528),
(86530, 86536, 0, -86528),
(86531, 86536, 0, -86528),
(86537, 86528, 0, -86537),
(86538, 86528, 0, -86537),
(86539, 86537, 0, 0);

-- "Stay awhile and listen to Lothraxion": the gossip starts the client's conversation (ConversationLine 78343), its end credits.
SET @MENU := 10235394;
SET @CONVERSATION := 978343;
DELETE FROM `npc_text` WHERE `ID` = @MENU;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES (@MENU, 1, 297404, 0);
DELETE FROM `gossip_menu` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (@MENU, @MENU, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 235394;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (235394, @MENU, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `Flags`, `VerifiedBuild`) VALUES
(@MENU, @MENU, 0, 0, '<Stay awhile and listen.>', 1, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = @MENU;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(15, @MENU, 0, 9, 86530, 0, 0, 'Lothraxion - <Stay awhile and listen.> on First, The Shells'),
(15, @MENU, 0, 48, 459674, 0, 0, 'Lothraxion - <Stay awhile and listen.> until it was listened to');
DELETE FROM `conversation_template` WHERE `Id` = @CONVERSATION;
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(@CONVERSATION, 78343, 0, 0, 'conversation_voidstorm_lothraxion_and_decimus', 0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (78343, 78344, 78345, 78346, 78348, 78349, 78351, 85624, 78350, 85625, 78352);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(78343, 0, 0, 0, 0, 0),
(78344, 0, 1, 0, 0, 0),
(78345, 0, 1, 0, 0, 0),
(78346, 0, 1, 0, 0, 0),
(78348, 0, 0, 0, 0, 0),
(78349, 0, 1, 0, 0, 0),
(78351, 0, 0, 0, 0, 0),
(85624, 0, 0, 0, 0, 0),
(78350, 0, 1, 0, 0, 0),
(85625, 0, 0, 0, 0, 0),
(78352, 0, 1, 0, 0, 0);
DELETE FROM `conversation_actors` WHERE `ConversationId` = @CONVERSATION;
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(@CONVERSATION, 978343, 99402031, 0, 0, 0, 0, 0, 0),
(@CONVERSATION, 978344, 99910100, 1, 0, 0, 0, 0, 0);

-- The Shadowguard and their elementals attack; their levels follow the zone's rares (levels 80 to 90). Money as looted there by a level 88.
UPDATE `creature_template` SET `faction` = 14, `AIName` = 'SmartAI' WHERE `entry` IN (236857, 236859, 236860, 237886, 238581, 241040, 236093, 236863, 236864, 238588, 241041, 235388, 248697);
UPDATE `creature_template` SET `AIName` = '' WHERE `entry` = 236863;
UPDATE `creature_template` SET `faction` = 1665, `AIName` = 'SmartAI' WHERE `entry` = 235647;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (235710, 239465);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3321 WHERE `DifficultyID` = 0 AND `Entry` IN (236857, 236859, 236860, 237886, 238581, 241040, 236093, 236863, 236864, 238588, 241041, 235388, 235647, 235710, 239465, 248697);
UPDATE `creature_template_difficulty` SET `GoldMin` = 10000, `GoldMax` = 48000 WHERE `DifficultyID` = 0 AND `Entry` IN (236857, 236859, 237886, 238588, 241041, 236093, 236860);
-- The turret takes part only as the source of its explosion. The captive is freed by its spell click.
UPDATE `creature_template` SET `unit_flags` = `unit_flags` | 33554432 | 512 WHERE `entry` = 239465;
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216, `unit_flags` = `unit_flags` | 256 | 512 WHERE `entry` = 235710;
DELETE FROM `creature_template_addon` WHERE `entry` = 235710;
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES (235710, '1246795');
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 235710;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES (235710, 1259069, 1, 0);

-- A Recommissioned Mech always holds an Empty Manacell; the ethereals hold one at times (the chance is an estimate).
UPDATE `creature_loot_template` SET `Chance` = 50 WHERE `Entry` IN (236857, 236859, 237886) AND `Item` = 237380;
-- Arcane Remnants: a Manacapturer gives 6 to 8, the object on the ground 8.
UPDATE `creature_loot_template` SET `MinCount` = 6, `MaxCount` = 8 WHERE `Entry` = 236093 AND `Item` = 237744;
UPDATE `gameobject_template` SET `Data1` = 526844 WHERE `entry` = 526844;
DELETE FROM `gameobject_loot_template` WHERE `Entry` = 526844;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(526844, 0, 237744, 100, 1, 1, 0, 8, 8, 'Arcane Remnant');
-- The Cracked Holokey starts its quest: Siphoners, Netherdrifters and Warders carry one (the chance is an estimate).
DELETE FROM `creature_loot_template` WHERE `Item` = 241000 AND `Entry` IN (236857, 236859, 237886);
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(236857, 0, 241000, 35, 0, 1, 0, 1, 1, 'Cracked Holokey'),
(236859, 0, 241000, 35, 0, 1, 0, 1, 1, 'Cracked Holokey'),
(237886, 0, 241000, 35, 0, 1, 0, 1, 1, 'Cracked Holokey');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 1 AND `SourceEntry` = 241000 AND `SourceGroup` IN (236857, 236859, 237886);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `NegativeCondition`, `Comment`) VALUES
(1, 236857, 241000, 8, 86536, 0, 0, 'Cracked Holokey - after Reliable Enemies'),
(1, 236857, 241000, 14, 86528, 0, 0, 'Cracked Holokey - A Cracked Holokey not taken'),
(1, 236857, 241000, 2, 241000, 1, 1, 'Cracked Holokey - none carried'),
(1, 236859, 241000, 8, 86536, 0, 0, 'Cracked Holokey - after Reliable Enemies'),
(1, 236859, 241000, 14, 86528, 0, 0, 'Cracked Holokey - A Cracked Holokey not taken'),
(1, 236859, 241000, 2, 241000, 1, 1, 'Cracked Holokey - none carried'),
(1, 237886, 241000, 8, 86536, 0, 0, 'Cracked Holokey - after Reliable Enemies'),
(1, 237886, 241000, 14, 86528, 0, 0, 'Cracked Holokey - A Cracked Holokey not taken'),
(1, 237886, 241000, 2, 241000, 1, 1, 'Cracked Holokey - none carried');

-- What is said, as heard at the refinery.
DELETE FROM `creature_text` WHERE `CreatureID` IN (235388, 235389, 235393, 235647, 235710, 235713, 235714, 235717, 236860, 242619, 242620);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(235389, 0, 0, 'We''ll secure the canisters and disrupt their operations. Stay close, Arator.', 12, 0, 100, 1, 0, 0, 0, 0, 'Alleria Windrunner'),
(235393, 0, 0, 'I was about to say the same to you.', 12, 0, 100, 1, 0, 0, 0, 0, 'Arator'),
(235714, 0, 0, 'You live up to your legend, mother.', 12, 0, 100, 1, 0, 0, 0, 0, 'Arator'),
(235717, 0, 0, 'And you fight well. But don''t be in a rush to make your own.', 12, 0, 100, 1, 0, 0, 0, 0, 'Alleria Windrunner'),
(235710, 0, 0, 'The Void devours its own. We have nothing left.', 12, 0, 100, 1, 0, 0, 0, 0, 'Unraveling Captive'),
(235710, 1, 0, 'Is this what you wanted, Salhadaar?', 12, 0, 100, 1, 0, 0, 0, 0, 'Unraveling Captive'),
(235710, 2, 0, 'Xal''atath has taken control. Our people are lost.', 12, 0, 100, 1, 0, 0, 0, 0, 'Unraveling Captive'),
(235710, 3, 0, 'A mortal savior, here? Then all is not lost.', 12, 0, 100, 1, 0, 0, 0, 0, 'Unraveling Captive'),
(236860, 0, 0, 'I fade away.', 12, 0, 100, 1, 0, 0, 0, 0, 'Devouring Enforcer'),
(242620, 0, 0, 'This is not what I was promised. We toil endlessly while your monsters monitor our every move.', 12, 0, 100, 1, 0, 0, 0, 0, 'Echo-Missive of Salhadaar'),
(242619, 0, 0, 'Such ingratitude is unbecoming of you, Salhadaar. I have provided you with a rare gift. An opportunity to prove your right to rule.', 12, 0, 100, 1, 0, 0, 0, 0, 'Echo-Missive of Xal''atath'),
(242620, 1, 0, 'Do you think I cannot see the trap you have set? The peril that now faces my people should our operation at Mid''Ar fail?', 12, 0, 100, 1, 0, 0, 0, 0, 'Echo-Missive of Salhadaar'),
(242619, 1, 0, 'Oh, there''s no "trap" to be sprung here. You need merely succeed at your task, and all will be well. For both you... and your people.', 12, 0, 100, 1, 0, 0, 0, 0, 'Echo-Missive of Xal''atath'),
(242620, 2, 0, 'The Shadowguard risk everything to strengthen the Devouring Host. Should Windrunner discover what we are doing--', 12, 0, 100, 1, 0, 0, 0, 0, 'Echo-Missive of Salhadaar'),
(242619, 2, 0, 'Then it would be in your best interest to eliminate her, wouldn''t it? You''ve let her scurry around for far too long as it is.', 12, 0, 100, 1, 0, 0, 0, 0, 'Echo-Missive of Xal''atath'),
(242620, 3, 0, 'Windrunner will not prevent me from turning the naaru to the Void. I will claim the power I was promised!', 12, 0, 100, 1, 0, 0, 0, 0, 'Echo-Missive of Salhadaar'),
(235713, 0, 0, 'They''ve taken a naaru prisoner? We cannot allow these monsters to possess a being of pure Light!', 12, 0, 100, 1, 0, 0, 0, 0, 'Lothraxion'),
(235388, 0, 0, 'More power. All will become Void.', 12, 0, 100, 1, 0, 0, 0, 0, 'Tempest Keeper'),
(235647, 0, 0, 'Burn in the Light, wretch!', 12, 0, 100, 1, 0, 0, 0, 0, 'Lothraxion'),
(235647, 1, 0, 'The Light prevails. I expect Decimus puts up even less of a fight.', 12, 0, 100, 1, 0, 0, 0, 0, 'Lothraxion');

-- Abilities as listed for each creature (Wowhead); their timers are estimates. The four rescues of a player are answered in order.
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` IN (521829, 523393, 523395, 529752);
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` IN (235388, 235389, 235394, 235647, 235710, 235717, 236093, 236857, 236859, 236860, 236864, 237886, 238581, 238588, 239465, 241040, 241041, 248697))
  OR (`source_type` = 1 AND `entryorguid` IN (521829, 523393, 523395, 529752))
  OR (`source_type` = 9 AND `entryorguid` IN (23538900, 23571700, 23571701, 52182900, 52339300, 52339500));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(235394, 0, 0, 1, '', 62, 0, 100, 0, 10235394, 0, 0, 0, 0, '', 143, @CONVERSATION, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lothraxion - On gossip select - Start the conversation with Decimus'),
(235394, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lothraxion - On link - Close gossip'),
(235389, 0, 0, 0, '', 19, 0, 100, 0, 86531, 0, 0, 0, 0, '', 80, 23538900, 2, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Alleria Windrunner - On Work Disruption accepted - Talk with Arator'),
(23538900, 9, 0, 0, '', 0, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Alleria Windrunner - Alleria speaks'),
(23538900, 9, 1, 0, '', 0, 0, 100, 0, 5500, 5500, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 19, 235393, 30, 0, 0, NULL, 0, 0, 0, 0, 'Alleria Windrunner - Arator answers'),
(235717, 0, 0, 0, '', 20, 0, 100, 0, 86531, 0, 0, 0, 0, '', 80, 23571700, 2, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Alleria Windrunner - On Work Disruption rewarded - Talk with Arator'),
(235717, 0, 1, 0, '', 20, 0, 100, 0, 86537, 0, 0, 0, 0, '', 80, 23571701, 2, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Alleria Windrunner - On Network Insecurity rewarded - The final message'),
(23571700, 9, 0, 0, '', 0, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 19, 235714, 30, 0, 0, NULL, 0, 0, 0, 0, 'Alleria Windrunner - Arator speaks'),
(23571700, 9, 1, 0, '', 0, 0, 100, 0, 4000, 4000, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Alleria Windrunner - Alleria answers'),
(23571701, 9, 0, 0, '', 0, 0, 100, 0, 1000, 1000, 0, 0, 0, '', 12, 242620, 3, 18000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 3, 0, 0, 0, 'Alleria Windrunner - Summon the Echo-Missive of Salhadaar'),
(23571701, 9, 1, 0, '', 0, 0, 100, 0, 1000, 1000, 0, 0, 0, '', 1, 3, 0, 0, 0, 0, 0, 0, NULL, 19, 242620, 15, 0, 0, NULL, 0, 0, 0, 0, 'Alleria Windrunner - The Echo-Missive speaks'),
(23571701, 9, 2, 0, '', 0, 0, 100, 0, 9000, 9000, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 19, 235713, 40, 0, 0, NULL, 0, 0, 0, 0, 'Alleria Windrunner - Lothraxion answers'),
(236857, 0, 0, 0, '', 0, 0, 100, 0, 0, 1000, 3000, 4500, 0, '', 11, 1246881, 4096, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Manaforge Siphoner - In Combat - Cast ''Umbra Bolt'''),
(236859, 0, 0, 0, '', 0, 0, 100, 0, 3000, 6000, 18000, 24000, 0, '', 11, 1246945, 4096, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Manaforge Netherdrifter - In Combat - Cast ''Arm Arcano Emitter'''),
(237886, 0, 0, 0, '', 0, 0, 100, 0, 3000, 6000, 18000, 24000, 0, '', 11, 1246945, 4096, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Manaforge Warder - In Combat - Cast ''Arm Arcano Emitter'''),
(238588, 0, 0, 0, '', 0, 0, 100, 0, 3000, 6000, 18000, 24000, 0, '', 11, 1246945, 4096, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Manaforge Engineer - In Combat - Cast ''Arm Arcano Emitter'''),
(241041, 0, 0, 0, '', 0, 0, 100, 0, 3000, 6000, 18000, 24000, 0, '', 11, 1246945, 4096, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Manaforge Netherrider - In Combat - Cast ''Arm Arcano Emitter'''),
(236860, 0, 0, 0, '', 4, 0, 100, 0, 0, 0, 0, 0, 0, '', 11, 1251586, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Devouring Enforcer - On Aggro - Cast ''Umbral Shell'''),
(236860, 0, 1, 0, '', 0, 0, 100, 0, 5000, 8000, 9000, 13000, 0, '', 11, 1251645, 4096, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Devouring Enforcer - In Combat - Cast ''Shadow Slam'''),
(236860, 0, 2, 0, '', 6, 0, 30, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Devouring Enforcer - On Death - Talk'),
(238581, 0, 0, 0, '', 0, 0, 100, 0, 3000, 6000, 14000, 19000, 0, '', 11, 1230608, 4096, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Recommissioned Mech - In Combat - Cast ''Dazing Gauntlet'''),
(238581, 0, 1, 0, '', 0, 0, 100, 0, 8000, 11000, 17000, 23000, 0, '', 11, 1230619, 4096, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Recommissioned Mech - In Combat - Cast ''Crushing Stomp'''),
(238581, 0, 2, 0, '', 83, 0, 100, 0, 1230619, 0, 0, 0, 0, '', 11, 1230634, 2, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Recommissioned Mech - On Spell ''Crushing Stomp'' - Cast ''Crushing Stomp'''),
(241040, 0, 0, 0, '', 0, 0, 100, 0, 4000, 7000, 13000, 18000, 0, '', 11, 1251682, 4096, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Netherbreaker - In Combat - Cast ''Null Strike'''),
(241040, 0, 1, 0, '', 0, 0, 100, 0, 9000, 12000, 19000, 25000, 0, '', 11, 1251754, 4096, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Netherbreaker - In Combat - Cast ''Void Crash'''),
(236093, 0, 0, 0, '', 0, 0, 100, 0, 0, 1000, 3000, 4500, 0, '', 11, 1246881, 4096, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Forge Manacapturer - In Combat - Cast ''Umbra Bolt'''),
(236093, 0, 1, 0, '', 0, 0, 100, 0, 5000, 8000, 15000, 20000, 0, '', 11, 1246914, 4096, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Forge Manacapturer - In Combat - Cast ''Binding Hex'''),
(236864, 0, 0, 0, '', 0, 0, 100, 0, 4000, 7000, 14000, 19000, 0, '', 11, 1253614, 4096, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Conflux Monstrosity - In Combat - Cast ''Arcane Deluge'''),
(248697, 0, 0, 1, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, '', 8, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Arcano Emitter - On Just Summoned - Set React State Passive'),
(248697, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 103, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Arcano Emitter - On link - Root'),
(248697, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 11, 1246947, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Arcano Emitter - On link - Cast ''Arcano Surge'''),
(248697, 0, 3, 0, '', 83, 0, 100, 0, 1246947, 0, 0, 0, 0, '', 41, 500, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Arcano Emitter - On Spell ''Arcano Surge'' - Despawn'),
(239465, 0, 0, 0, '', 8, 0, 100, 0, 1223228, 0, 0, 0, 0, '', 11, 1223238, 2, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Haywire Turret - On Spellhit ''Ping Nearby'' - Cast ''Haywire Explosion'''),
(235710, 0, 0, 0, '', 8, 0, 100, 0, 1259069, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Unraveling Captive - On Spellhit ''Release Captive'' - Talk to a player''s first rescue'),
(235710, 0, 1, 0, '', 8, 0, 100, 0, 1259069, 0, 0, 0, 0, '', 1, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Unraveling Captive - On Spellhit ''Release Captive'' - Talk to a player''s second rescue'),
(235710, 0, 2, 0, '', 8, 0, 100, 0, 1259069, 0, 0, 0, 0, '', 1, 2, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Unraveling Captive - On Spellhit ''Release Captive'' - Talk to a player''s third rescue'),
(235710, 0, 3, 0, '', 8, 0, 100, 0, 1259069, 0, 0, 0, 0, '', 1, 3, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Unraveling Captive - On Spellhit ''Release Captive'' - Talk to a player''s fourth rescue'),
(235710, 0, 4, 5, '', 8, 0, 100, 0, 1259069, 0, 0, 0, 0, '', 28, 1246795, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Unraveling Captive - On Spellhit ''Release Captive'' - Remove the prison'),
(235710, 0, 5, 6, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 235710, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Unraveling Captive - On link - Quest credit'),
(235710, 0, 6, 7, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 83, 16777216, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Unraveling Captive - On link - Remove the spell click'),
(235710, 0, 7, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 6000, 60, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Unraveling Captive - On link - Despawn, respawn in a minute'),
(235710, 0, 8, 0, '', 11, 0, 100, 0, 0, 0, 0, 0, 0, '', 82, 16777216, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Unraveling Captive - On Respawn - Add the spell click'),
(521829, 1, 0, 0, '', 64, 0, 100, 0, 1, 0, 0, 0, 0, '', 80, 52182900, 2, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ethereal Console - On used - Play the message'),
(52182900, 9, 0, 0, '', 0, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 242620, 3, 24000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 2.5, 2, 0, 0, 'Ethereal Console - Summon the Echo-Missive of Salhadaar'),
(52182900, 9, 1, 0, '', 0, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 242619, 3, 24000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 2.5, -2, 0, 0, 'Ethereal Console - Summon the Echo-Missive of Xal''atath'),
(52182900, 9, 2, 0, '', 0, 0, 100, 0, 1000, 1000, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 19, 242620, 15, 0, 0, NULL, 0, 0, 0, 0, 'Ethereal Console - Salhadaar speaks'),
(52182900, 9, 3, 0, '', 0, 0, 100, 0, 9000, 9000, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 19, 242619, 15, 0, 0, NULL, 0, 0, 0, 0, 'Ethereal Console - Xal''atath answers'),
(523393, 1, 0, 0, '', 64, 0, 100, 0, 1, 0, 0, 0, 0, '', 80, 52339300, 2, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ethereal Console - On used - Play the message'),
(52339300, 9, 0, 0, '', 0, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 242620, 3, 24000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 2.5, 2, 0, 0, 'Ethereal Console - Summon the Echo-Missive of Salhadaar'),
(52339300, 9, 1, 0, '', 0, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 242619, 3, 24000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 2.5, -2, 0, 0, 'Ethereal Console - Summon the Echo-Missive of Xal''atath'),
(52339300, 9, 2, 0, '', 0, 0, 100, 0, 1000, 1000, 0, 0, 0, '', 1, 1, 0, 0, 0, 0, 0, 0, NULL, 19, 242620, 15, 0, 0, NULL, 0, 0, 0, 0, 'Ethereal Console - Salhadaar speaks'),
(52339300, 9, 3, 0, '', 0, 0, 100, 0, 9000, 9000, 0, 0, 0, '', 1, 1, 0, 0, 0, 0, 0, 0, NULL, 19, 242619, 15, 0, 0, NULL, 0, 0, 0, 0, 'Ethereal Console - Xal''atath answers'),
(523395, 1, 0, 0, '', 64, 0, 100, 0, 1, 0, 0, 0, 0, '', 80, 52339500, 2, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ethereal Console - On used - Play the message'),
(52339500, 9, 0, 0, '', 0, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 242620, 3, 24000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 2.5, 2, 0, 0, 'Ethereal Console - Summon the Echo-Missive of Salhadaar'),
(52339500, 9, 1, 0, '', 0, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 242619, 3, 24000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 2.5, -2, 0, 0, 'Ethereal Console - Summon the Echo-Missive of Xal''atath'),
(52339500, 9, 2, 0, '', 0, 0, 100, 0, 1000, 1000, 0, 0, 0, '', 1, 2, 0, 0, 0, 0, 0, 0, NULL, 19, 242620, 15, 0, 0, NULL, 0, 0, 0, 0, 'Ethereal Console - Salhadaar speaks'),
(52339500, 9, 3, 0, '', 0, 0, 100, 0, 9000, 9000, 0, 0, 0, '', 1, 2, 0, 0, 0, 0, 0, 0, NULL, 19, 242619, 15, 0, 0, NULL, 0, 0, 0, 0, 'Ethereal Console - Xal''atath answers'),
(529752, 1, 0, 0, '', 64, 0, 100, 0, 1, 0, 0, 0, 0, '', 12, 235388, 4, 120000, 0, 3, 0, 0, NULL, 8, 0, 0, 0, 0, NULL, 366.9, 1294.5, -343.44, 4.9, 'Ethereal Console - On used - Summon the Tempest Keeper'),
(235388, 0, 0, 1, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Tempest Keeper - On Just Summoned - Talk'),
(235388, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 235647, 4, 15000, 0, 1, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, -7, 3, 0, 0, 'Tempest Keeper - On link - Summon Lothraxion'),
(235388, 0, 2, 0, '', 0, 0, 100, 0, 3000, 5000, 9000, 13000, 0, '', 11, 1252802, 4096, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Tempest Keeper - In Combat - Cast ''Expunging Strike'''),
(235388, 0, 3, 0, '', 0, 0, 100, 0, 7000, 10000, 18000, 24000, 0, '', 11, 1252095, 4096, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Tempest Keeper - In Combat - Cast ''Curse of Dread'''),
(235388, 0, 4, 0, '', 6, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 1, 0, 0, 0, 0, 0, 0, NULL, 19, 235647, 60, 0, 0, NULL, 0, 0, 0, 0, 'Tempest Keeper - On Death - Lothraxion speaks'),
(235647, 0, 0, 0, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, '', 49, 0, 0, 0, 0, 0, 0, 0, NULL, 19, 235388, 40, 0, 0, NULL, 0, 0, 0, 0, 'Lothraxion - On Just Summoned - Attack the Tempest Keeper'),
(235647, 0, 1, 0, '', 4, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lothraxion - On Aggro - Talk');

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 22 AND ((`SourceId` = 0 AND `SourceEntry` = 235710) OR (`SourceId` = 1 AND `SourceEntry` IN (521829, 523393, 523395, 529752))))
  OR (`SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 235710) OR (`SourceTypeOrReferenceId` = 13 AND `SourceEntry` IN (1223228, 1223179));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 235710, 0, 0, 48, 0, 464330, 0, 0, 0, 'Unraveling Captive - line 1 at the rescue after 0'),
(22, 2, 235710, 0, 0, 48, 0, 464330, 0, 1, 0, 'Unraveling Captive - line 2 at the rescue after 1'),
(22, 3, 235710, 0, 0, 48, 0, 464330, 0, 2, 0, 'Unraveling Captive - line 3 at the rescue after 2'),
(22, 4, 235710, 0, 0, 48, 0, 464330, 0, 3, 0, 'Unraveling Captive - line 4 at the rescue after 3'),
(22, 1, 521829, 1, 0, 9, 0, 86537, 0, 0, 0, 'Ethereal Console - the message on Network Insecurity'),
(22, 1, 523393, 1, 0, 9, 0, 86537, 0, 0, 0, 'Ethereal Console - the message on Network Insecurity'),
(22, 1, 523395, 1, 0, 9, 0, 86537, 0, 0, 0, 'Ethereal Console - the message on Network Insecurity'),
(22, 1, 529752, 1, 0, 9, 0, 86537, 0, 0, 0, 'Ethereal Console - the Tempest Keeper on Network Insecurity'),
(22, 1, 529752, 1, 0, 48, 0, 458700, 0, 0, 0, 'Ethereal Console - a Tempest Keeper of the player''s own while the final message is missing'),
(18, 235710, 1259069, 0, 0, 9, 0, 86531, 0, 0, 0, 'Unraveling Captive - Release Captive on Work Disruption'),
(13, 1, 1223228, 0, 0, 51, 0, 5, 239465, 0, 0, 'Ping Nearby hits the Haywire Turret'),
(13, 1, 1223179, 0, 0, 51, 0, 5, 236857, 0, 0, 'Turret Explosion hits the refinery''s creatures'),
(13, 1, 1223179, 0, 1, 51, 0, 5, 236859, 0, 0, 'Turret Explosion hits the refinery''s creatures'),
(13, 1, 1223179, 0, 2, 51, 0, 5, 236860, 0, 0, 'Turret Explosion hits the refinery''s creatures'),
(13, 1, 1223179, 0, 3, 51, 0, 5, 237886, 0, 0, 'Turret Explosion hits the refinery''s creatures'),
(13, 1, 1223179, 0, 4, 51, 0, 5, 238581, 0, 0, 'Turret Explosion hits the refinery''s creatures'),
(13, 1, 1223179, 0, 5, 51, 0, 5, 241040, 0, 0, 'Turret Explosion hits the refinery''s creatures'),
(13, 1, 1223179, 0, 6, 51, 0, 5, 236093, 0, 0, 'Turret Explosion hits the refinery''s creatures'),
(13, 1, 1223179, 0, 7, 51, 0, 5, 236863, 0, 0, 'Turret Explosion hits the refinery''s creatures'),
(13, 1, 1223179, 0, 8, 51, 0, 5, 236864, 0, 0, 'Turret Explosion hits the refinery''s creatures'),
(13, 1, 1223179, 0, 9, 51, 0, 5, 238588, 0, 0, 'Turret Explosion hits the refinery''s creatures'),
(13, 1, 1223179, 0, 10, 51, 0, 5, 241041, 0, 0, 'Turret Explosion hits the refinery''s creatures');

-- Spawns: one creature per point seen in the area (Wowhead), moved up to a few yards apart; heights are the ground's. Facings, wandering
-- and the two minutes of respawn are estimates.
DELETE FROM `creature` WHERE `guid` BETWEEN 99910100 AND 99910234;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99910100, 235392, 2771, '0', 0, 713.90, 1068.90, -295.26, 3.1, 120, 0, 0),
(99910101, 235393, 2771, '0', 0, 715.60, 1078.60, -295.48, 3.6, 120, 0, 0),
(99910102, 235714, 2771, '0', 0, 205.00, 1118.50, -286.37, 3.0, 120, 0, 0),
(99910103, 235718, 2771, '0', 0, 186.50, 1120.50, -286.69, 5.2, 120, 0, 0),
(99910104, 236857, 2771, '0', 1, 502.50, 1345.40, -312.11, 4.01, 120, 0, 0),
(99910105, 236857, 2771, '0', 1, 556.80, 1243.60, -331.85, 0.84, 120, 0, 0),
(99910106, 236857, 2771, '0', 1, 461.80, 1162.30, -375.54, 1.03, 120, 0, 0),
(99910107, 236857, 2771, '0', 1, 611.00, 1141.90, -335.87, 4.7, 120, 0, 0),
(99910108, 236857, 2771, '0', 1, 597.40, 1141.90, -337.23, 2.55, 120, 0, 0),
(99910109, 236857, 2771, '0', 1, 678.80, 1121.60, -322.60, 3.08, 120, 0, 0),
(99910110, 236857, 2771, '0', 1, 488.90, 1101.20, -379.54, 2.6, 120, 0, 0),
(99910111, 236857, 2771, '0', 1, 353.30, 1101.20, -343.68, 1.16, 120, 0, 0),
(99910112, 236857, 2771, '0', 1, 380.40, 1070.70, -348.09, 3.59, 120, 0, 0),
(99910113, 236857, 2771, '0', 1, 611.00, 1040.20, -343.68, 5.71, 120, 0, 0),
(99910114, 236857, 2771, '0', 1, 597.40, 1040.20, -338.71, 1.46, 120, 0, 0),
(99910115, 236857, 2771, '0', 1, 366.90, 958.80, -349.35, 2.47, 120, 0, 0),
(99910116, 236859, 2771, '0', 1, 136.30, 1426.80, -364.57, 0.21, 120, 0, 0),
(99910117, 236859, 2771, '0', 1, 129.50, 1426.80, -373.73, 3.48, 120, 0, 0),
(99910118, 236859, 2771, '0', 1, 129.50, 1355.50, -356.91, 2.22, 120, 0, 0),
(99910119, 236859, 2771, '0', 1, 149.90, 1325.00, -379.44, 1.04, 120, 0, 0),
(99910120, 236859, 2771, '0', 1, 488.90, 1314.90, -340.85, 3.89, 120, 0, 0),
(99910121, 236859, 2771, '0', 1, 502.50, 1264.00, -365.85, 4.29, 120, 0, 0),
(99910122, 236859, 2771, '0', 1, 326.20, 1223.30, -351.11, 2.89, 120, 0, 0),
(99910123, 236859, 2771, '0', 1, 353.30, 1203.00, -349.41, 4.95, 120, 0, 0),
(99910124, 236859, 2771, '0', 1, 570.30, 1182.60, -341.29, 1.77, 120, 0, 0),
(99910125, 236859, 2771, '0', 1, 705.90, 1162.30, -317.76, 5.54, 120, 0, 0),
(99910126, 236859, 2771, '0', 1, 394.00, 1141.90, -368.52, 5.43, 120, 0, 0),
(99910127, 236859, 2771, '0', 1, 285.50, 1111.40, -325.17, 1.19, 120, 0, 0),
(99910128, 236859, 2771, '0', 1, 611.00, 1101.20, -341.79, 3.58, 120, 0, 0),
(99910129, 236859, 2771, '0', 1, 492.87, 1100.74, -379.81, 2.31, 120, 0, 0),
(99910130, 236859, 2771, '0', 1, 461.80, 1101.20, -379.22, 3.16, 120, 0, 0),
(99910131, 236859, 2771, '0', 1, 488.90, 1080.90, -380.53, 5.63, 120, 0, 0),
(99910132, 236859, 2771, '0', 1, 611.00, 1060.50, -343.87, 2.63, 120, 0, 0),
(99910133, 236859, 2771, '0', 1, 597.40, 1060.50, -342.29, 3.85, 120, 0, 0),
(99910134, 236859, 2771, '0', 1, 394.00, 1040.20, -348.82, 1.69, 120, 0, 0),
(99910135, 236860, 2771, '0', 0, 323.04, 1225.83, -350.71, 1.37, 120, 0, 0),
(99910136, 236860, 2771, '0', 0, 414.30, 1203.00, -351.23, 0.56, 120, 0, 0),
(99910137, 236860, 2771, '0', 0, 339.80, 1203.00, -350.13, 0.43, 120, 0, 0),
(99910138, 236860, 2771, '0', 0, 116.00, 1172.40, -235.73, 4.75, 120, 0, 0),
(99910139, 236860, 2771, '0', 0, 407.60, 1162.30, -364.21, 5.23, 120, 0, 0),
(99910140, 236860, 2771, '0', 0, 597.81, 1137.92, -337.02, 1.11, 120, 0, 0),
(99910141, 236860, 2771, '0', 0, 397.64, 1143.55, -368.21, 0.31, 120, 0, 0),
(99910142, 236860, 2771, '0', 0, 299.10, 1141.90, -327.86, 0.72, 120, 0, 0),
(99910143, 236860, 2771, '0', 0, 607.79, 1103.58, -341.15, 1.74, 120, 0, 0),
(99910144, 236860, 2771, '0', 0, 611.00, 1080.90, -343.78, 4.71, 120, 0, 0),
(99910145, 236860, 2771, '0', 0, 407.60, 938.50, -358.54, 4.61, 120, 0, 0),
(99910146, 236860, 2771, '0', 0, 394.00, 918.10, -349.45, 5.99, 120, 0, 0),
(99910147, 237886, 2771, '0', 1, 421.10, 1203.00, -351.59, 3.88, 120, 0, 0),
(99910148, 237886, 2771, '0', 1, 421.10, 1182.60, -355.01, 2.97, 120, 0, 0),
(99910149, 237886, 2771, '0', 1, 611.00, 1162.30, -334.27, 4.74, 120, 0, 0),
(99910150, 237886, 2771, '0', 1, 597.40, 1162.30, -337.12, 3.96, 120, 0, 0),
(99910151, 237886, 2771, '0', 1, 692.40, 1141.90, -322.82, 0.76, 120, 0, 0),
(99910152, 237886, 2771, '0', 1, 488.90, 1141.90, -379.44, 4.35, 120, 0, 0),
(99910153, 237886, 2771, '0', 1, 434.70, 1060.50, -368.71, 4.3, 120, 0, 0),
(99910154, 237886, 2771, '0', 1, 624.60, 1040.20, -344.57, 2.46, 120, 0, 0),
(99910155, 237886, 2771, '0', 1, 543.20, 1019.80, -368.87, 1.55, 120, 0, 0),
(99910156, 237886, 2771, '0', 1, 488.90, 1019.80, -372.42, 5.41, 120, 0, 0),
(99910157, 237886, 2771, '0', 1, 380.40, 999.50, -348.88, 1.99, 120, 0, 0),
(99910158, 238581, 2771, '0', 0, 516.10, 1304.70, -344.03, 3.79, 120, 6, 1),
(99910159, 238581, 2771, '0', 0, 556.80, 1264.00, -332.70, 0.99, 120, 6, 1),
(99910160, 238581, 2771, '0', 0, 434.70, 1223.30, -353.14, 1.7, 120, 6, 1),
(99910161, 238581, 2771, '0', 0, 516.10, 1203.00, -364.56, 0.49, 120, 6, 1),
(99910162, 238581, 2771, '0', 0, 556.80, 1182.60, -344.26, 1.03, 120, 6, 1),
(99910163, 238581, 2771, '0', 0, 295.28, 1140.73, -328.16, 0.5, 120, 6, 1),
(99910164, 238581, 2771, '0', 0, 674.83, 1122.43, -324.84, 0.39, 120, 6, 1),
(99910165, 238581, 2771, '0', 0, 665.20, 1121.60, -324.27, 2.22, 120, 6, 1),
(99910166, 238581, 2771, '0', 0, 502.50, 1101.20, -379.74, 1.16, 120, 6, 1),
(99910167, 238581, 2771, '0', 0, 350.52, 1104.08, -343.50, 3.84, 120, 6, 1),
(99910168, 238581, 2771, '0', 0, 516.10, 1080.90, -379.38, 3.35, 120, 6, 1),
(99910169, 238581, 2771, '0', 0, 612.21, 1064.37, -343.85, 1.35, 120, 6, 1),
(99910170, 238581, 2771, '0', 0, 597.09, 1064.54, -343.10, 2.82, 120, 6, 1),
(99910171, 238581, 2771, '0', 0, 434.70, 999.50, -371.41, 4.86, 120, 6, 1),
(99910172, 238581, 2771, '0', 0, 339.80, 999.50, -343.13, 5.34, 120, 6, 1),
(99910173, 238581, 2771, '0', 0, 369.39, 955.67, -349.66, 6.01, 120, 6, 1),
(99910174, 235710, 2771, '0', 0, 543.20, 1264.00, -331.33, 3.83, 60, 0, 0),
(99910175, 235710, 2771, '0', 0, 461.80, 1264.00, -352.31, 0.87, 60, 0, 0),
(99910176, 235710, 2771, '0', 0, 475.40, 1243.60, -361.13, 4.37, 60, 0, 0),
(99910177, 235710, 2771, '0', 0, 353.30, 1182.60, -351.58, 2.25, 60, 0, 0),
(99910178, 235710, 2771, '0', 0, 464.65, 1165.11, -375.62, 5.04, 60, 0, 0),
(99910179, 235710, 2771, '0', 0, 484.76, 1101.92, -379.72, 1.23, 60, 0, 0),
(99910180, 235710, 2771, '0', 0, 492.49, 1021.67, -371.90, 3.74, 60, 0, 0),
(99910181, 235710, 2771, '0', 0, 343.56, 998.13, -343.21, 6.04, 60, 0, 0),
(99910182, 235710, 2771, '0', 0, 339.80, 979.10, -338.19, 4.34, 60, 0, 0),
(99910183, 241040, 2771, '0', 0, 461.47, 1158.26, -375.90, 4.47, 120, 0, 0),
(99910184, 241040, 2771, '0', 0, 488.43, 1097.13, -379.81, 1.15, 120, 0, 0),
(99910185, 241040, 2771, '0', 0, 543.20, 1080.90, -377.74, 3.94, 120, 0, 0),
(99910186, 241040, 2771, '0', 0, 502.50, 1080.90, -379.99, 3.63, 120, 0, 0),
(99910187, 236093, 2771, '0', 0, 326.20, 1447.10, -306.19, 4.67, 120, 0, 0),
(99910188, 236093, 2771, '0', 0, 217.70, 1426.80, -378.23, 2.2, 120, 0, 0),
(99910189, 236093, 2771, '0', 0, 136.30, 1406.40, -362.10, 6.15, 120, 0, 0),
(99910190, 236093, 2771, '0', 0, 136.30, 1386.10, -364.60, 1.03, 120, 0, 0),
(99910191, 236093, 2771, '0', 0, 122.80, 1386.10, -363.19, 2.15, 120, 0, 0),
(99910192, 236093, 2771, '0', 0, 271.90, 1365.70, -351.06, 4.33, 120, 0, 0),
(99910193, 236093, 2771, '0', 0, 258.40, 1365.70, -348.65, 3.39, 120, 0, 0),
(99910194, 236093, 2771, '0', 0, 149.90, 1243.60, -305.32, 0.41, 120, 0, 0),
(99910195, 236093, 2771, '0', 0, 177.00, 1182.60, -311.79, 1.97, 120, 0, 0),
(99910196, 236863, 2771, '0', 0, 231.20, 1447.10, -377.99, 0.64, 120, 6, 1),
(99910197, 236863, 2771, '0', 0, 380.40, 1406.40, -327.08, 1.88, 120, 6, 1),
(99910198, 236863, 2771, '0', 0, 353.30, 1365.70, -351.34, 2.27, 120, 6, 1),
(99910199, 236863, 2771, '0', 0, 312.60, 1365.70, -350.86, 2.84, 120, 6, 1),
(99910200, 236863, 2771, '0', 0, 177.00, 1365.70, -377.47, 0.61, 120, 6, 1),
(99910201, 236863, 2771, '0', 0, 271.90, 1264.00, -351.88, 0.82, 120, 6, 1),
(99910202, 236863, 2771, '0', 0, 258.40, 1264.00, -357.72, 3.98, 120, 6, 1),
(99910203, 236863, 2771, '0', 0, 177.00, 1243.60, -304.71, 2.29, 120, 6, 1),
(99910204, 236864, 2771, '0', 0, 271.90, 1528.50, -345.35, 1.31, 120, 6, 1),
(99910205, 236864, 2771, '0', 0, 328.07, 1443.51, -306.06, 5.7, 120, 6, 1),
(99910206, 236864, 2771, '0', 0, 213.98, 1425.32, -378.23, 4.01, 120, 6, 1),
(99910207, 236864, 2771, '0', 0, 366.90, 1406.40, -329.07, 6.02, 120, 6, 1),
(99910208, 236864, 2771, '0', 0, 407.60, 1365.70, -345.27, 3.8, 120, 6, 1),
(99910209, 236864, 2771, '0', 0, 380.40, 1365.70, -349.96, 2.3, 120, 6, 1),
(99910210, 236864, 2771, '0', 0, 268.29, 1363.86, -351.05, 0.47, 120, 6, 1),
(99910211, 236864, 2771, '0', 0, 230.06, 1328.42, -362.72, 6.03, 120, 6, 1),
(99910212, 236864, 2771, '0', 0, 285.50, 1284.30, -350.16, 5.44, 120, 6, 1),
(99910213, 236864, 2771, '0', 0, 190.60, 1243.60, -305.17, 2.34, 120, 6, 1),
(99910214, 238588, 2771, '0', 1, 421.10, 1345.40, -349.93, 0.94, 120, 0, 0),
(99910215, 238588, 2771, '0', 1, 312.60, 1345.40, -352.20, 5.25, 120, 0, 0),
(99910216, 238588, 2771, '0', 1, 244.80, 1325.00, -362.88, 0.14, 120, 0, 0),
(99910217, 238588, 2771, '0', 1, 299.10, 1264.00, -350.80, 2.79, 120, 0, 0),
(99910218, 238588, 2771, '0', 1, 163.40, 1243.60, -304.81, 1.49, 120, 0, 0),
(99910219, 238588, 2771, '0', 1, 190.60, 1182.60, -311.36, 2.27, 120, 0, 0),
(99910220, 241041, 2771, '0', 1, 258.40, 1559.00, -375.96, 3.29, 120, 0, 0),
(99910221, 241041, 2771, '0', 1, 319.40, 1518.30, -302.42, 1.04, 120, 0, 0),
(99910222, 241041, 2771, '0', 1, 271.90, 1447.10, -373.30, 4.85, 120, 0, 0),
(99910223, 241041, 2771, '0', 1, 258.40, 1447.10, -375.69, 3.13, 120, 0, 0),
(99910224, 241041, 2771, '0', 1, 308.79, 1364.34, -351.57, 2.24, 120, 0, 0),
(99910225, 241041, 2771, '0', 1, 190.60, 1365.70, -378.86, 4.48, 120, 0, 0),
(99910226, 241041, 2771, '0', 1, 246.32, 1328.70, -362.31, 5.8, 120, 0, 0),
(99910227, 241041, 2771, '0', 1, 448.20, 1304.70, -351.87, 2.81, 120, 0, 0),
(99910228, 241041, 2771, '0', 1, 244.80, 1284.30, -357.51, 4.88, 120, 0, 0),
(99910229, 241041, 2771, '0', 1, 339.80, 1264.00, -342.76, 0.28, 120, 0, 0),
(99910230, 241041, 2771, '0', 1, 326.20, 1243.60, -343.85, 0.35, 120, 0, 0),
(99910231, 239465, 2771, '0', 0, 556.80, 1223.30, -330.65, 0.28, 120, 0, 0),
(99910232, 239465, 2771, '0', 0, 590.70, 1121.60, -334.34, 2.8, 120, 0, 0),
(99910233, 239465, 2771, '0', 0, 336.40, 1099.00, -342.30, 1.26, 120, 0, 0),
(99910234, 239465, 2771, '0', 0, 396.70, 1044.30, -349.29, 3.09, 120, 0, 0);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99475545 AND 99475548 AND `id` = 521829;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99910100 AND 99910128;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99910100, 509568, 2771, '0', 556.80, 1223.30, -331.15, 3.05, 0.9989515, 0.0457803, 120, 255, 1),
(99910101, 509568, 2771, '0', 590.70, 1121.60, -334.84, 4.6, 0.7457052, -0.6662760, 120, 255, 1),
(99910102, 509568, 2771, '0', 336.40, 1099.00, -342.80, 0.8, 0.3894183, 0.9210610, 120, 255, 1),
(99910103, 509568, 2771, '0', 396.70, 1044.30, -349.79, 1.61, 0.7208306, 0.6931112, 120, 255, 1),
(99910104, 527969, 2771, '0', 434.70, 1294.50, -350.09, 1.5, 0.6816388, 0.7316889, 120, 255, 1),
(99910105, 527969, 2771, '0', 384.50, 1208.00, -350.25, 0.15, 0.0749297, 0.9971888, 120, 255, 1),
(99910106, 527969, 2771, '0', 638.10, 1080.90, -340.19, 3.8, 0.9463001, -0.3232896, 120, 255, 1),
(99910107, 527969, 2771, '0', 540.00, 994.40, -366.65, 5.57, 0.3490833, -0.9370917, 120, 255, 1),
(99910108, 528315, 2771, '0', 482.20, 1243.60, -366.55, 4.26, 0.8476778, -0.5305113, 120, 255, 1),
(99910109, 528316, 2771, '0', 488.90, 1121.60, -379.48, 1.16, 0.5480239, 0.8364626, 120, 255, 1),
(99910110, 521829, 2771, '0', 227.86, 1325.03, -362.72, 3.66, 0.9665944, -0.2563109, 30, 255, 1),
(99910111, 523393, 2771, '0', 124.78, 1394.20, -363.27, 1.32, 0.6131169, 0.7899922, 30, 255, 1),
(99910112, 523395, 2771, '0', 272.62, 1378.94, -351.17, 0.12, 0.0599640, 0.9982005, 30, 255, 1),
(99910113, 529752, 2771, '0', 368.91, 1283.32, -343.44, 1.6, 0.7173561, 0.6967067, 30, 255, 1),
(99910114, 504349, 2771, '0', 286.10, 1169.40, -329.30, 4.89, 0.6416079, -0.7670328, 120, 255, 1),
(99910115, 528315, 2771, '0', 486.20, 1242.72, -366.91, 4.43, 0.7995783, -0.6005619, 120, 255, 1),
(99910116, 528316, 2771, '0', 485.14, 1120.10, -379.51, 5.52, 0.3723990, -0.9280727, 120, 255, 1),
(99910117, 526844, 2771, '0', 387.20, 1559.00, -306.49, 5.57, 0.3490833, -0.9370917, 120, 255, 1),
(99910118, 526844, 2771, '0', 258.40, 1508.10, -345.73, 4.78, 0.6828032, -0.7306023, 120, 255, 1),
(99910119, 526844, 2771, '0', 326.20, 1436.90, -305.87, 3.7, 0.9612752, -0.2755902, 120, 255, 1),
(99910120, 526844, 2771, '0', 407.60, 1426.80, -299.91, 2.8, 0.9854497, 0.1699671, 120, 255, 1),
(99910121, 526844, 2771, '0', 400.80, 1426.80, -299.40, 4.41, 0.8055438, -0.5925362, 120, 255, 1),
(99910122, 526844, 2771, '0', 210.90, 1416.60, -378.23, 3.54, 0.9802245, -0.1978888, 120, 255, 1),
(99910123, 526844, 2771, '0', 197.30, 1416.60, -378.23, 1.25, 0.5850973, 0.8109631, 120, 255, 1),
(99910124, 526844, 2771, '0', 312.60, 1335.20, -351.12, 5.78, 0.2489468, -0.9685172, 120, 255, 1),
(99910125, 526844, 2771, '0', 373.70, 1304.70, -343.44, 2.15, 0.8795902, 0.4757322, 120, 255, 1),
(99910126, 526844, 2771, '0', 265.20, 1304.70, -355.88, 3.44, 0.9888898, -0.1486507, 120, 255, 1),
(99910127, 526844, 2771, '0', 346.50, 1284.30, -343.44, 3.59, 0.9749715, -0.2223300, 120, 255, 1),
(99910128, 526844, 2771, '0', 153.57, 1241.88, -305.17, 2.06, 0.8572990, 0.5148188, 120, 255, 1);
