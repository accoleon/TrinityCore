-- Atal'Aman (Zul'Aman): Show Us Your Worth (86717), Important Amani (86719), Armed by Light (86716), Twilight Bled (86718) and Rituals
-- Cut Short (86715).

-- Each quest has one giver and one ender. Zul'jarra and Zul'jan at the Altar of Malacrass open the chapter, Zul'jan on Talonstrike Terrace
-- takes both quests and gives the next, and the three heroes in Ragemaw Terrace send the player back to the altar.
DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN ((236522, 86717), (236588, 86719));
DELETE FROM `creature_questender` WHERE (`id`, `quest`) IN ((236522, 86716), (236558, 86717), (236541, 86718), (236542, 86715), (236570, 86715));

-- The order: both quests of the altar follow Amani Clarion Call (86711) and open Armed by Light together, which opens the two quests of
-- Firewing Terrace. In the storyline Everything We Worked For (86721) stands beside Armed by Light and is not asked for here.
DELETE FROM `quest_template_addon` WHERE `ID` IN (86715, 86716, 86717, 86718, 86719);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`, `ScriptName`) VALUES
(86717, 86711, 0, -86717, 'SmartQuest'),
(86719, 86711, 0, -86717, ''),
(86716, 86717, 0, 0, ''),
(86718, 86716, 0, 0, 'SmartQuest'),
(86715, 86716, 0, 0, '');

-- The givers stand at the points the client's quest data names; the altar holds each hero once at the start of the chapter.
UPDATE `creature` SET `position_x` = 4719, `position_y` = -6205, `position_z` = 184.42 WHERE `guid` = 99482250 AND `id` = 236540;
UPDATE `creature` SET `position_x` = 4724, `position_y` = -6210, `position_z` = 184.55 WHERE `guid` = 99482251 AND `id` = 236541;
UPDATE `creature` SET `position_x` = 4719, `position_y` = -6213, `position_z` = 184.73 WHERE `guid` = 99482252 AND `id` = 236542;
UPDATE `creature` SET `position_x` = 5036, `position_y` = -6569, `position_z` = 218.66 WHERE `guid` = 99482253 AND `id` = 236559;
DELETE FROM `creature` WHERE (`guid`, `id`) IN ((99482254, 236559), (99482258, 236570), (99482259, 236570), (99482263, 236588), (99482265, 236588));
-- Loa Speaker Kinduru stands on the terrace's floor.
UPDATE `creature` SET `position_z` = 255.80 WHERE `guid` = 99886002 AND `id` = 237301;

-- The Twilight's Blade attacks. Levels are those of the zone's other cultists; health and damage are their scale of the client's values.
UPDATE `creature_template` SET `faction` = 14, `BaseAttackTime` = 2000, `AIName` = 'SmartAI' WHERE `entry` IN (236519, 236546, 236550, 236562, 244744);
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (236576, 236578, 236579, 236580, 236581);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 4283, `HealthModifier` = 0.15, `DamageModifier` = 0.1 WHERE `DifficultyID` = 0 AND `Entry` IN (236519, 236546, 236550);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 4283, `HealthModifier` = 0.3, `DamageModifier` = 0.1 WHERE `DifficultyID` = 0 AND `Entry` = 244744;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 4283, `HealthModifier` = 0.6, `DamageModifier` = 0.2 WHERE `DifficultyID` = 0 AND `Entry` = 236562;

-- An Injured Amani is evacuated by a spell click with a cast.
UPDATE `creature_template` SET `npcflag` = (`npcflag` & ~1) | 16777216, `unit_flags` = `unit_flags` | 512, `RegenHealth` = 0, `AIName` = 'SmartAI' WHERE `entry` = 245196;
DELETE FROM `creature_template_addon` WHERE `entry` = 245196;
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES (245196, '1237385');
UPDATE `creature` SET `curHealthPct` = 35 WHERE `id` = 245196 AND `guid` BETWEEN 99887058 AND 99887070;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 245196;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES (245196, 250404, 1, 0);

-- What the elders say when spoken to, and what Kinduru answers about the loa and his staff.
DELETE FROM `npc_text` WHERE `ID` IN (10236591, 10237301, 99237301, 99237302);
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(10236591, 1, 283676, 0),
(10237301, 1, 283682, 0),
(99237301, 1, 291166, 0),
(99237302, 1, 291172, 0);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (10236591, 10237301, 99237301, 99237302);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10236591, 10236591, 0),
(10237301, 10237301, 0),
(99237301, 99237301, 0),
(99237302, 99237302, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 10237301 AND `OptionID` IN (1, 2);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `Flags`, `ActionMenuID`, `VerifiedBuild`) VALUES
(10237301, 99237301, 1, 0, 'Who are Akil''zon and Halazzi?', 0, 99237301, 0),
(10237301, 99237302, 2, 0, 'Why is your staff important?', 0, 99237302, 0);

-- What is said on the terraces.
DELETE FROM `creature_text` WHERE `CreatureID` IN (236546, 236550, 236562, 245196);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(245196, 0, 0, 'I think I can make it to safety now.', 12, 0, 100, 0, 0, 0, 0, 0, 'Injured Amani'),
(245196, 0, 1, 'I''ve lived here for years. Where will I go?', 12, 0, 100, 0, 0, 0, 0, 0, 'Injured Amani'),
(245196, 0, 2, 'What is happening to our great city?', 12, 0, 100, 0, 0, 0, 0, 0, 'Injured Amani'),
(245196, 0, 3, 'Where did Zul''jan take the elite guards?', 12, 0, 100, 0, 0, 0, 0, 0, 'Injured Amani'),
(236546, 0, 0, 'The power of the void will destroy you!', 12, 0, 100, 0, 0, 0, 0, 0, 'Twilight Ritualist'),
(236546, 0, 1, 'I am one with the endless Void.', 12, 0, 100, 0, 0, 0, 0, 0, 'Twilight Ritualist'),
(236546, 1, 0, 'The Void... takes me.', 12, 0, 100, 0, 0, 0, 0, 0, 'Twilight Ritualist'),
(236546, 2, 0, 'I summon power to overwhelm the Amani!', 12, 0, 100, 0, 0, 0, 0, 0, 'Twilight Ritualist'),
(236550, 0, 0, 'Mor''duun will show you no mercy.', 12, 0, 100, 0, 0, 0, 0, 0, 'Twilight Trollbreaker'),
(236550, 0, 1, 'The Twilight''s Blade will cull your meaningless life.', 12, 0, 100, 0, 0, 0, 0, 0, 'Twilight Trollbreaker'),
(236550, 0, 2, 'You will fall at Mor''duun''s feet.', 12, 0, 100, 0, 0, 0, 0, 0, 'Twilight Trollbreaker'),
(236550, 0, 3, 'I am one with the endless Void.', 12, 0, 100, 0, 0, 0, 0, 0, 'Twilight Trollbreaker'),
(236550, 1, 0, 'The Void... takes me.', 12, 0, 100, 0, 0, 0, 0, 0, 'Twilight Trollbreaker'),
(236562, 0, 0, 'You no gettin'' to Mor''duun! You be a corpse present to Xal''atath instead!', 14, 0, 100, 0, 0, 0, 0, 0, 'Benvis Bladespatter');

-- Abilities as listed for each creature (Wowhead) and seen in retail videos; their timers are estimates.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (236519, 236546, 236550, 236562, 236576, 236578, 236579, 236580, 236581, 244744, 245196);
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` IN (236590, 236591, 237301) AND `id` = 10) OR (`source_type` = 5 AND `entryorguid` IN (86717, 86718)) OR (`source_type` = 12 AND `entryorguid` = 99880020);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(236546, 0, 0, 0, '', 0, 0, 100, 0, 0, 500, 3500, 4700, 0, '', 11, 443111, 64, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Ritualist - In Combat - Cast ''Shadow Bolt'''),
(236580, 0, 0, 0, '', 0, 0, 100, 0, 0, 500, 3500, 4700, 0, '', 11, 443111, 64, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Acolyte - In Combat - Cast ''Shadow Bolt'''),
(236579, 0, 0, 0, '', 0, 0, 100, 0, 0, 500, 3500, 4700, 0, '', 11, 443111, 64, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Spellmaster - In Combat - Cast ''Shadow Bolt'''),
(236579, 0, 1, 0, '', 0, 0, 100, 0, 6000, 9000, 15000, 20000, 0, '', 11, 1255713, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Spellmaster - In Combat - Cast ''Nightfall'''),
(236550, 0, 0, 0, '', 0, 0, 100, 0, 3000, 5000, 7000, 10000, 0, '', 11, 1255461, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Trollbreaker - In Combat - Cast ''Slice'''),
(236581, 0, 0, 0, '', 0, 0, 100, 0, 3000, 5000, 7000, 10000, 0, '', 11, 1255461, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Slasher - In Combat - Cast ''Slice'''),
(236519, 0, 0, 0, '', 0, 0, 100, 0, 3000, 5000, 7000, 10000, 0, '', 11, 1255461, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Thief - In Combat - Cast ''Slice'''),
(236576, 0, 0, 0, '', 0, 0, 100, 0, 3000, 6000, 8000, 12000, 0, '', 11, 1254935, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Untethered Shadow - In Combat - Cast ''Shadow Strike'''),
(236578, 0, 0, 0, '', 0, 0, 100, 0, 3000, 6000, 9000, 13000, 0, '', 11, 1283368, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Lynxskinner - In Combat - Cast ''Stab'''),
(244744, 0, 0, 0, '', 0, 0, 100, 0, 0, 500, 3500, 4700, 0, '', 11, 1257774, 64, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Lightburner - In Combat - Cast ''Shadow Bolt'''),
(244744, 0, 1, 0, '', 0, 0, 100, 0, 5000, 8000, 14000, 18000, 0, '', 11, 1257104, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Lightburner - In Combat - Cast ''Sullen Shadowball'''),
(236562, 0, 0, 0, '', 0, 0, 100, 0, 4000, 6000, 12000, 15000, 0, '', 11, 449584, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Benvis Bladespatter - In Combat - Cast ''Deep Cut'''),
(236562, 0, 1, 0, '', 0, 0, 100, 0, 8000, 10000, 14000, 18000, 0, '', 11, 1272295, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Benvis Bladespatter - In Combat - Cast ''Void Bash'''),
(236562, 0, 2, 0, '', 31, 0, 100, 0, 449584, 0, 0, 0, 0, '', 11, 449585, 2, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Benvis Bladespatter - On target spellhit ''Deep Cut'' - Cast its bleed'),
(236562, 0, 3, 0, '', 4, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Benvis Bladespatter - On Aggro - Yell'),
(236546, 0, 3, 0, '', 4, 0, 25, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Ritualist - On Aggro - Talk'),
(236546, 0, 4, 0, '', 6, 0, 25, 0, 0, 0, 0, 0, 0, '', 1, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Ritualist - On Death - Talk'),
(236550, 0, 3, 0, '', 4, 0, 25, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Trollbreaker - On Aggro - Talk'),
(236550, 0, 4, 0, '', 6, 0, 25, 0, 0, 0, 0, 0, 0, '', 1, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Trollbreaker - On Death - Talk'),
(236546, 0, 5, 0, '', 1, 0, 100, 0, 15000, 60000, 90000, 180000, 0, '', 1, 2, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Ritualist - Out of Combat - Talk'),
(245196, 0, 0, 1, '', 8, 0, 100, 0, 250404, 0, 0, 0, 0, '', 33, 245196, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Injured Amani - On Spellhit ''Evacuating'' - Quest credit'),
(245196, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Injured Amani - On link - Talk'),
(245196, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 83, 16777216, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Injured Amani - On link - Remove the spell click'),
(245196, 0, 3, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 5000, 30, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Injured Amani - On link - Despawn, respawn in half a minute'),
(245196, 0, 4, 0, '', 11, 0, 100, 0, 0, 0, 0, 0, 0, '', 82, 16777216, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Injured Amani - On Respawn - Add the spell click'),
(236590, 0, 10, 0, '', 62, 0, 100, 0, 10236590, 0, 0, 0, 0, '', 143, 978617, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Elder Doru - On gossip option 0 - Start ''I hope Zul''jan brought more lightwood back'''),
(236591, 0, 10, 0, '', 62, 0, 100, 0, 10236591, 0, 0, 0, 0, '', 143, 978618, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Torundo the Grizzled - On gossip option 0 - Start ''Thanks for clearing de way'''),
(237301, 0, 10, 0, '', 62, 0, 100, 0, 10237301, 0, 0, 0, 0, '', 143, 978619, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Loa Speaker Kinduru - On gossip option 0 - Start ''I need my staff'''),
(86717, 5, 0, 0, '', 47, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 978598, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Show Us Your Worth - On accepted - Liadrin, Zul''jarra and Zul''jan speak'),
(86717, 5, 1, 0, '', 49, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 982620, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Show Us Your Worth - On completion - Mor''duun speaks'),
(86718, 5, 0, 0, '', 49, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 982621, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Bled - On completion - Mor''duun speaks'),
(99880020, 12, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 982357, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Important Amani, Talonstrike Terrace - On unit enter - Zul''jan speaks to his uncle');

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 22 AND ((`SourceId` = 0 AND `SourceEntry` = 245196) OR (`SourceId` = 12 AND `SourceEntry` = 99880020))) OR (`SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 245196);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(18, 245196, 250404, 0, 0, 47, 0, 86717, 8, 0, 0, 'Injured Amani - Evacuating while Show Us Your Worth is in progress'),
(22, 1, 99880020, 12, 0, 48, 0, 458882, 0, 1, 0, 'Talonstrike Terrace - Elder Doru was told to evacuate'),
(22, 1, 99880020, 12, 0, 48, 0, 458883, 0, 1, 0, 'Talonstrike Terrace - Torundo the Grizzled was told to evacuate'),
(22, 1, 99880020, 12, 0, 48, 0, 458884, 0, 0, 0, 'Talonstrike Terrace - Loa Speaker Kinduru was not told to evacuate');

-- Zul'jan pleads with his uncle as the player comes near. The radius is an estimate.
DELETE FROM `areatrigger` WHERE `SpawnId` = 99880020;
DELETE FROM `areatrigger_create_properties` WHERE `Id` = 99880020 AND `IsCustom` = 1;
DELETE FROM `areatrigger_template` WHERE `Id` = 99880020 AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(99880020, 1, 0, 0, 0, 0);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99880020, 1, 99880020, 1, 0, -1, 0, 15, 15, 'SmartAreaTriggerAI');
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99880020, 99880020, 1, 0, '0', 5326, -6114, 255.80, 0, 'SmartAreaTriggerAI', 'Important Amani - near Loa Speaker Kinduru');

-- The dialogue. The texts and their chains are the client's ConversationLine rows; a conversation id is the id of its first line + 900000,
-- as the client data holds no conversation ids for these lines. Lady Liadrin's portrait camera is the one her other lines use; 119 is
-- the common one of humanoid speakers.
DELETE FROM `conversation_template` WHERE `Id` IN (978598, 978617, 978618, 978619, 982357, 982359, 982360, 982620, 982621, 984643);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (978598, 978617, 978618, 978619, 982357, 982359, 982360, 982620, 982621, 984643);
DELETE FROM `conversation_line_template` WHERE `Id` IN (78598, 78599, 84221, 78617, 78618, 82817, 78619, 81533, 82357, 82358, 82359, 82360, 82620, 82621, 84643);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(978598, 78598, 0, 0, '', 0),
(978617, 78617, 0, 0, '', 0),
(978618, 78618, 0, 0, '', 0),
(978619, 78619, 0, 0, '', 0),
(982357, 82357, 0, 0, '', 0),
(982359, 82359, 0, 0, '', 0),
(982360, 82360, 0, 0, '', 0),
(982620, 82620, 0, 0, '', 0),
(982621, 82621, 0, 0, '', 0),
(984643, 84643, 0, 0, '', 0);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(78598, 1894, 0, 0, 0, 0),
(78599, 119, 1, 0, 0, 0),
(84221, 119, 2, 0, 0, 0),
(78617, 119, 0, 0, 0, 0),
(78618, 119, 0, 0, 0, 0),
(82817, 119, 0, 0, 0, 0),
(78619, 119, 0, 0, 0, 0),
(81533, 119, 1, 0, 0, 0),
(82357, 119, 0, 0, 0, 0),
(82358, 119, 1, 0, 0, 0),
(82359, 119, 0, 0, 0, 0),
(82360, 119, 0, 0, 0, 0),
(82620, 119, 0, 0, 1, 0),
(82621, 119, 0, 0, 1, 0),
(84643, 119, 0, 0, 1, 0);
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(978598, 0, 0, 0, 236570, 136435, 0, 0, 0),
(978598, 0, 0, 1, 236559, 125149, 0, 0, 0),
(978598, 0, 0, 2, 236558, 125150, 0, 0, 0),
(978617, 0, 0, 0, 236590, 138883, 0, 0, 0),
(978618, 0, 0, 0, 236591, 127882, 0, 0, 0),
(978619, 0, 0, 0, 237301, 131262, 0, 0, 0),
(978619, 0, 0, 1, 236558, 125150, 0, 0, 0),
(982357, 0, 0, 0, 236558, 125150, 0, 0, 0),
(982357, 0, 0, 1, 237301, 131262, 0, 0, 0),
(982359, 0, 0, 0, 237301, 131262, 0, 0, 0),
(982360, 0, 0, 0, 236558, 125150, 0, 0, 0),
(982620, 0, 0, 0, 236514, 125202, 0, 0, 0),
(982621, 0, 0, 0, 236514, 125202, 0, 0, 0),
(984643, 0, 0, 0, 236514, 125202, 0, 0, 0);

-- Mor'duun mocks the player once the ritualists are dead; Zul'jan doubts his uncle over the searched belongings; the staff is found.
DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (457321, 462017, 461615);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `ConversationID`, `UpdatePhaseShift`, `UpdateZoneAuras`) VALUES
(457321, 984643, 0, 0),
(462017, 982360, 0, 0),
(461615, 982359, 0, 0);

-- Spawns: points seen in the area (Wowhead) and the quest's own point for Benvis Bladespatter; heights are the ground's. Facings,
-- wandering and respawn times are estimates. The cultists already standing on Swiftclaw Terrace return as fast.
UPDATE `creature` SET `spawntimesecs` = 120 WHERE `guid` BETWEEN 99887021 AND 99887057 AND `id` IN (236576, 236578, 236579, 236580, 236581);
DELETE FROM `creature` WHERE `guid` BETWEEN 99930000 AND 99930199;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curHealthPct`, `MovementType`) VALUES
(99930000, 236581, 0, '0', 1, 5224.50, -6386.50, 181.66, 2.03, 120, 4, NULL, 1),
(99930001, 236581, 0, '0', 1, 5105.80, -6389.60, 180.17, 0.95, 120, 4, NULL, 1),
(99930002, 236581, 0, '0', 1, 5361.50, -6406.50, 182.38, 4.09, 120, 4, NULL, 1),
(99930003, 236581, 0, '0', 1, 5351.30, -6417.20, 181.69, 0.45, 120, 4, NULL, 1),
(99930004, 236581, 0, '0', 1, 5376.90, -6474.00, 182.34, 3.37, 120, 4, NULL, 1),
(99930005, 236580, 0, '0', 1, 5210.10, -6334.30, 181.10, 2.30, 120, 0, NULL, 0),
(99930006, 236580, 0, '0', 1, 5228.50, -6509.30, 181.85, 0.36, 120, 0, NULL, 0),
(99930007, 236580, 0, '0', 1, 5298.10, -6576.90, 181.14, 3.19, 120, 0, NULL, 0),
(99930008, 236580, 0, '0', 1, 5363.60, -6669.00, 181.18, 0.24, 120, 0, NULL, 0),
(99930009, 236580, 0, '0', 1, 5351.30, -6681.30, 181.18, 2.72, 120, 0, NULL, 0),
(99930010, 236579, 0, '0', 1, 5228.50, -6494.00, 179.97, 0.44, 120, 0, NULL, 0),
(99930011, 236579, 0, '0', 1, 5216.30, -6524.70, 183.69, 0.57, 120, 0, NULL, 0),
(99930012, 236579, 0, '0', 1, 5234.70, -6532.40, 181.13, 2.67, 120, 0, NULL, 0),
(99930013, 236579, 0, '0', 1, 5314.50, -6601.50, 181.17, 5.19, 120, 0, NULL, 0),
(99930014, 236578, 0, '0', 1, 5208.10, -6199.20, 208.58, 0.78, 120, 0, NULL, 0),
(99930015, 236578, 0, '0', 1, 5229.60, -6219.20, 207.00, 1.40, 120, 0, NULL, 0),
(99930016, 236578, 0, '0', 1, 5316.50, -6302.10, 193.75, 3.94, 120, 0, NULL, 0),
(99930017, 236578, 0, '0', 1, 5351.30, -6306.70, 192.27, 5.95, 120, 0, NULL, 0),
(99930018, 236578, 0, '0', 1, 5282.80, -6319.00, 195.25, 3.62, 120, 0, NULL, 0),
(99930019, 236578, 0, '0', 1, 5283.80, -6349.70, 195.05, 2.49, 120, 0, NULL, 0),
(99930020, 236578, 0, '0', 1, 5285.80, -6358.90, 194.83, 6.13, 120, 0, NULL, 0),
(99930021, 236578, 0, '0', 1, 5287.90, -6374.20, 194.83, 0.29, 120, 0, NULL, 0),
(99930022, 245196, 0, '0', 0, 5337.00, -6079.40, 255.74, 5.39, 30, 0, 35, 0),
(99930023, 245196, 0, '0', 0, 5359.50, -6147.00, 255.57, 1.82, 30, 0, 35, 0),
(99930024, 245196, 0, '0', 0, 5208.10, -6543.10, 183.92, 0.91, 30, 0, 35, 0),
(99930025, 236562, 0, '0', 1, 4727.00, -6390.00, 184.99, 0.74, 60, 8, NULL, 1),
(99930026, 236546, 0, '0', 1, 4716.10, -6256.00, 181.03, 1.94, 90, 0, NULL, 0),
(99930027, 236546, 0, '0', 1, 4866.40, -6263.70, 194.50, 5.13, 90, 0, NULL, 0),
(99930028, 236546, 0, '0', 1, 4725.30, -6266.80, 180.87, 1.13, 90, 0, NULL, 0),
(99930029, 236546, 0, '0', 1, 4839.80, -6268.30, 194.25, 3.65, 90, 0, NULL, 0),
(99930030, 236546, 0, '0', 1, 4879.70, -6277.50, 193.15, 4.01, 90, 0, NULL, 0),
(99930031, 236546, 0, '0', 1, 4880.80, -6294.40, 195.28, 2.34, 90, 0, NULL, 0),
(99930032, 236546, 0, '0', 1, 4837.80, -6309.70, 192.47, 3.44, 90, 0, NULL, 0),
(99930033, 236546, 0, '0', 1, 4741.60, -6312.80, 183.47, 0.39, 90, 0, NULL, 0),
(99930034, 236546, 0, '0', 1, 4839.80, -6322.00, 192.57, 0.37, 90, 0, NULL, 0),
(99930035, 236546, 0, '0', 1, 4756.00, -6322.00, 181.69, 1.29, 90, 0, NULL, 0),
(99930036, 236546, 0, '0', 1, 4903.30, -6334.30, 189.80, 4.27, 90, 0, NULL, 0),
(99930037, 236546, 0, '0', 1, 4919.60, -6361.90, 184.15, 2.69, 90, 0, NULL, 0),
(99930038, 236546, 0, '0', 1, 4794.80, -6371.20, 180.77, 1.97, 90, 0, NULL, 0),
(99930039, 236546, 0, '0', 1, 4744.70, -6380.40, 184.99, 3.68, 90, 0, NULL, 0),
(99930040, 236546, 0, '0', 1, 4792.80, -6383.40, 180.78, 2.85, 90, 0, NULL, 0),
(99930041, 236546, 0, '0', 1, 4762.10, -6383.40, 184.06, 1.88, 90, 0, NULL, 0),
(99930042, 236546, 0, '0', 1, 4876.70, -6386.50, 197.25, 4.99, 90, 0, NULL, 0),
(99930043, 236546, 0, '0', 1, 4831.70, -6386.50, 197.11, 4.39, 90, 0, NULL, 0),
(99930044, 236546, 0, '0', 1, 4749.80, -6392.70, 185.70, 1.53, 90, 0, NULL, 0),
(99930045, 236546, 0, '0', 1, 4767.20, -6394.20, 180.72, 3.61, 90, 0, NULL, 0),
(99930046, 236550, 0, '0', 1, 4757.00, -6237.60, 183.92, 3.30, 90, 4, NULL, 1),
(99930047, 236550, 0, '0', 1, 4700.70, -6245.30, 180.88, 5.50, 90, 4, NULL, 1),
(99930048, 236550, 0, '0', 1, 4751.90, -6248.30, 184.06, 4.58, 90, 4, NULL, 1),
(99930049, 236550, 0, '0', 1, 4738.60, -6259.10, 181.07, 1.81, 90, 4, NULL, 1),
(99930050, 236550, 0, '0', 1, 4717.10, -6279.00, 181.07, 6.16, 90, 4, NULL, 1),
(99930051, 236550, 0, '0', 1, 4792.80, -6303.60, 183.90, 0.74, 90, 4, NULL, 1),
(99930052, 236550, 0, '0', 1, 4781.50, -6311.30, 180.77, 2.63, 90, 4, NULL, 1),
(99930053, 236550, 0, '0', 1, 4772.30, -6319.00, 180.77, 4.75, 90, 4, NULL, 1),
(99930054, 236550, 0, '0', 1, 4921.70, -6334.30, 185.58, 0.95, 90, 4, NULL, 1),
(99930055, 236550, 0, '0', 1, 4848.00, -6355.80, 197.26, 3.07, 90, 4, NULL, 1),
(99930056, 236550, 0, '0', 1, 4774.40, -6355.80, 181.08, 0.25, 90, 4, NULL, 1),
(99930057, 236550, 0, '0', 1, 4850.10, -6368.10, 197.25, 4.20, 90, 4, NULL, 1),
(99930058, 236550, 0, '0', 1, 4774.40, -6371.20, 180.77, 4.80, 90, 4, NULL, 1),
(99930059, 236550, 0, '0', 1, 4841.90, -6377.30, 197.25, 3.60, 90, 4, NULL, 1),
(99930060, 236550, 0, '0', 1, 4923.70, -6380.40, 183.44, 5.50, 90, 4, NULL, 1),
(99930061, 236550, 0, '0', 1, 5045.40, -6381.90, 179.29, 1.97, 90, 4, NULL, 1),
(99930062, 236550, 0, '0', 1, 4860.30, -6383.40, 197.10, 4.37, 90, 4, NULL, 1),
(99930063, 236550, 0, '0', 1, 4897.10, -6386.50, 194.85, 3.73, 90, 4, NULL, 1),
(99930064, 236550, 0, '0', 1, 4908.40, -6389.60, 184.08, 3.64, 90, 4, NULL, 1),
(99930065, 236550, 0, '0', 1, 4923.70, -6392.70, 183.44, 2.86, 90, 4, NULL, 1),
(99930066, 236550, 0, '0', 1, 4781.50, -6395.70, 180.59, 5.27, 90, 4, NULL, 1),
(99930067, 236550, 0, '0', 1, 4923.70, -6404.90, 184.19, 5.93, 90, 4, NULL, 1),
(99930068, 236519, 0, '0', 1, 4919.60, -6074.80, 194.17, 2.98, 90, 4, NULL, 1),
(99930069, 236519, 0, '0', 1, 4929.90, -6107.10, 191.94, 4.17, 90, 4, NULL, 1),
(99930070, 236519, 0, '0', 1, 4955.40, -6110.10, 192.15, 0.38, 90, 4, NULL, 1),
(99930071, 236519, 0, '0', 1, 4899.20, -6116.30, 193.71, 4.41, 90, 4, NULL, 1),
(99930072, 236519, 0, '0', 1, 4930.90, -6117.80, 191.77, 4.06, 90, 4, NULL, 1),
(99930073, 236519, 0, '0', 1, 4955.40, -6128.60, 192.14, 6.24, 90, 4, NULL, 1),
(99930074, 236519, 0, '0', 1, 4924.70, -6131.60, 192.37, 5.16, 90, 4, NULL, 1),
(99930075, 236519, 0, '0', 1, 4943.10, -6151.60, 193.13, 1.79, 90, 4, NULL, 1),
(99930076, 236519, 0, '0', 1, 4919.60, -6170.00, 194.07, 2.42, 90, 4, NULL, 1),
(99930077, 236519, 0, '0', 1, 4917.60, -6183.80, 194.34, 4.20, 90, 4, NULL, 1),
(99930078, 236519, 0, '0', 1, 4911.40, -6199.20, 194.92, 0.14, 90, 4, NULL, 1),
(99930079, 236519, 0, '0', 1, 4801.00, -6199.20, 193.35, 2.90, 90, 4, NULL, 1),
(99930080, 236519, 0, '0', 1, 4850.10, -6259.10, 194.64, 1.06, 90, 4, NULL, 1),
(99930081, 244744, 0, '0', 1, 4859.30, -6082.50, 194.73, 0.74, 90, 0, NULL, 0),
(99930082, 244744, 0, '0', 1, 4764.10, -6122.40, 187.61, 0.37, 90, 0, NULL, 0),
(99930083, 244744, 0, '0', 1, 4848.00, -6125.50, 208.07, 4.82, 90, 0, NULL, 0),
(99930084, 244744, 0, '0', 1, 4764.10, -6131.60, 187.93, 0.81, 90, 0, NULL, 0),
(99930085, 244744, 0, '0', 1, 4921.70, -6153.10, 193.32, 1.56, 90, 0, NULL, 0),
(99930086, 244744, 0, '0', 1, 4852.10, -6159.30, 200.83, 2.46, 90, 0, NULL, 0),
(99930087, 244744, 0, '0', 1, 4908.40, -6188.40, 195.54, 5.47, 90, 0, NULL, 0),
(99930088, 244744, 0, '0', 1, 4846.00, -6236.00, 195.31, 0.51, 90, 0, NULL, 0);

-- A broken banner or weapon rack goes away for the player who broke it.
UPDATE `gameobject_template` SET `ScriptName` = 'go_atalaman_twilight_breakable' WHERE `entry` IN (506539, 506541);

-- The banners, weapon racks and belongings: a used one is spent for that player alone and ready again after a minute (an estimate).
UPDATE `gameobject` SET `spawntimesecs` = 60 WHERE `guid` IN (99475560, 99475567) AND `id` = 506504;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99930000 AND 99930099;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99930000, 506541, 0, '0', 5273.60, -6303.60, 195.79, 2.82, 0.9871001, 0.1601043, 60, 255, 1),
(99930001, 506541, 0, '0', 5176.40, -6348.10, 181.07, 3.45, 0.9881342, -0.1535933, 60, 255, 1),
(99930002, 506541, 0, '0', 5217.30, -6385.00, 181.39, 5.55, 0.3584366, -0.9335541, 60, 255, 1),
(99930003, 506541, 0, '0', 5385.10, -6386.50, 181.73, 5.15, 0.5367603, -0.8437348, 60, 255, 1),
(99930004, 506541, 0, '0', 5289.90, -6386.50, 194.83, 5.43, 0.4137712, -0.9103809, 60, 255, 1),
(99930005, 506541, 0, '0', 5217.30, -6395.70, 181.39, 1.75, 0.7675435, 0.6409969, 60, 255, 1),
(99930006, 506541, 0, '0', 5230.60, -6503.20, 179.90, 2.61, 0.9648836, 0.2626777, 60, 255, 1),
(99930007, 506541, 0, '0', 5242.50, -6503.00, 179.97, 2.25, 0.9022676, 0.4311765, 60, 255, 1),
(99930008, 506541, 0, '0', 5350.30, -6595.30, 181.59, 5.55, 0.3584366, -0.9335541, 60, 255, 1),
(99930009, 506541, 0, '0', 5361.50, -6599.90, 181.24, 6.01, 0.1361683, -0.9906857, 60, 255, 1),
(99930010, 506539, 0, '0', 5348.00, -6313.50, 190.01, 0.95, 0.4573384, 0.8892927, 60, 255, 1),
(99930011, 506539, 0, '0', 5290.50, -6352.50, 194.84, 1.11, 0.5269433, 0.8499004, 60, 255, 1),
(99930012, 506539, 0, '0', 5211.20, -6397.30, 181.17, 1.46, 0.6668696, 0.7451744, 60, 255, 1),
(99930013, 506539, 0, '0', 5203.00, -6398.80, 181.49, 1.47, 0.6705872, 0.7418308, 60, 255, 1),
(99930014, 506539, 0, '0', 5203.00, -6524.70, 183.64, 3.05, 0.9989515, 0.0457803, 60, 255, 1),
(99930015, 506539, 0, '0', 5212.00, -6547.00, 183.69, 3.70, 0.9612752, -0.2755902, 60, 255, 1),
(99930016, 506539, 0, '0', 5382.00, -6575.40, 181.18, 1.65, 0.7345478, 0.6785570, 60, 255, 1),
(99930017, 506539, 0, '0', 5333.90, -6586.10, 181.18, 0.03, 0.0149994, 0.9998875, 60, 255, 1),
(99930018, 506539, 0, '0', 5325.70, -6589.20, 181.17, 2.63, 0.9674621, 0.2530159, 60, 255, 1),
(99930019, 506539, 0, '0', 5339.00, -6593.80, 180.98, 2.32, 0.9168031, 0.3993395, 60, 255, 1),
(99930020, 506539, 0, '0', 5329.80, -6596.90, 182.27, 3.56, 0.9781966, -0.2076810, 60, 255, 1),
(99930021, 506539, 0, '0', 5305.30, -6642.90, 180.76, 5.99, 0.1460682, -0.9892745, 60, 255, 1),
(99930022, 506539, 0, '0', 5297.10, -6649.10, 180.48, 4.34, 0.8257850, -0.5639851, 60, 255, 1),
(99930023, 506504, 0, '0', 5330.80, -6127.00, 255.80, 3.24, 0.9987897, -0.0491838, 60, 255, 1),
(99930024, 506504, 0, '0', 5325.70, -6127.00, 255.80, 3.88, 0.9326150, -0.3608729, 60, 255, 1);
