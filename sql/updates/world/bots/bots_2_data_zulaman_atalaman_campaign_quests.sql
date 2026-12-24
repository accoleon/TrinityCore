-- Atal'Aman (Zul'Aman): Show Us Your Worth (86717), Important Amani (86719), Armed by Light (86716), Twilight Bled (86718) and Rituals
-- Cut Short (86715), Everything We Worked For (86721), The Amani Stand Strong (86712), Heart of the Amani (86722) and Isolation (86723).

-- Each quest has one giver and one ender. Zul'jarra and Zul'jan at the Altar of Malacrass open the chapter, Zul'jan on Talonstrike Terrace
-- takes both quests and gives the next, and the three heroes in Ragemaw Terrace send the player back to the altar.
DELETE FROM `creature_questender` WHERE (`id`, `quest`) IN ((236522, 86716), (236558, 86717), (236542, 86715), (236540, 86712), (236522, 86721));

-- The order: both quests of the altar follow Amani Clarion Call (86711) and open the two of Talonstrike Terrace, Armed by Light and
-- Everything We Worked For. Those two together open the three quests of Firewing Terrace, and the three together Break the Blade (86720).
DELETE FROM `quest_template_addon` WHERE `ID` IN (86712, 86715, 86716, 86717, 86718, 86719, 86720, 86721, 86722, 86723);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`, `ProvidedItemCount`, `ScriptName`) VALUES
(86717, 86711, 0, -86717, 0, 'SmartQuest'),
(86719, 86711, 0, -86717, 0, ''),
(86716, 86717, 0, -86716, 0, ''),
(86721, 86717, 0, -86716, 0, 'SmartQuest'),
(86712, 86716, 0, -86712, 1, 'SmartQuest'),
(86715, 86716, 0, -86712, 0, 'SmartQuest'),
(86718, 86716, 0, -86712, 0, 'SmartQuest'),
(86720, 86712, 0, 0, 0, ''),
(86722, 86720, 0, 0, 0, 'SmartQuest'),
(86723, 86722, 0, 0, 0, 'SmartQuest');

-- The Twilight's Blade attacks. Levels are those of the zone's other cultists; health and damage are their scale of the client's values.
UPDATE `creature_template` SET `faction` = 14, `BaseAttackTime` = 2000, `AIName` = 'SmartAI' WHERE `entry` IN (236519, 236546, 236550, 236562, 244744);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 4283, `HealthModifier` = 0.15, `DamageModifier` = 0.1 WHERE `DifficultyID` = 0 AND `Entry` IN (236546, 236550);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 4283, `HealthModifier` = 0.6, `DamageModifier` = 0.2 WHERE `DifficultyID` = 0 AND `Entry` = 236562;

-- An Injured Amani is evacuated by a spell click with a cast.
DELETE FROM `creature_template_addon` WHERE `entry` = 245196;
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES (245196, '1237385');
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 245196;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES (245196, 250404, 1, 0);

-- A Demoralized Defender kneels unarmed until the player offers a weapon, a spell click with a cast.
UPDATE `creature_template` SET `npcflag` = 16777216, `unit_flags` = `unit_flags` | 512, `AIName` = 'SmartAI' WHERE `entry` = 236518;
DELETE FROM `creature_template_addon` WHERE `entry` = 236518;
INSERT INTO `creature_template_addon` (`entry`, `StandState`) VALUES (236518, 8);
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 236518;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES (236518, 1223258, 1, 0);

-- What the elders say when spoken to, and what Kinduru answers about the loa and his staff.
DELETE FROM `npc_text` WHERE `ID` IN (10236591, 10236659, 10237301, 99237301, 99237302, 99258689, 99258691, 99258694, 99241893);
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(10236591, 1, 283676, 0),
(10237301, 1, 283682, 0),
(99237301, 1, 291166, 0),
(99237302, 1, 291172, 0),
(10236659, 1, 296554, 0),
(99241893, 1, 292060, 0),
(99258689, 1, 292059, 0),
(99258691, 1, 292061, 0),
(99258694, 1, 292062, 0);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (10236659, 99237301, 99237302, 99241893, 99258689, 99258691, 99258694);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(99237301, 99237301, 0),
(99237302, 99237302, 0),
(10236659, 10236659, 0),
(99241893, 99241893, 0),
(99258689, 99258689, 0),
(99258691, 99258691, 0),
(99258694, 99258694, 0);

-- The council of Zari Lodge: Zul'jarra calls the meeting, the others have a word for the player who asks them.
UPDATE `creature_template` SET `KillCredit1` = 252125, `faction` = 35, `npcflag` = 3, `AIName` = 'SmartAI' WHERE `entry` = 236659;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` IN (241893, 258689, 258691, 258694);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (236659, 241893, 258689, 258691, 258694);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(236659, 10236659),
(241893, 99241893),
(258689, 99258689),
(258691, 99258691),
(258694, 99258694);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 10236659;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(10236659, 135893, 0, '<Find a seat for the meeting>', 1),
(10236659, 138031, 1, '<Skip the tense tribal meeting.>', 1);

-- What is said on the terraces.
DELETE FROM `creature_text` WHERE `CreatureID` IN (236518, 236546, 236550, 236562, 245196);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(245196, 0, 0, 'I think I can make it to safety now.', 12, 0, 100, 0, 0, 0, 0, 0, 'Injured Amani'),
(245196, 0, 1, 'I''ve lived here for years. Where will I go?', 12, 0, 100, 0, 0, 0, 0, 0, 'Injured Amani'),
(245196, 0, 2, 'What is happening to our great city?', 12, 0, 100, 0, 0, 0, 0, 0, 'Injured Amani'),
(245196, 0, 3, 'Where did Zul''jan take the elite guards?', 12, 0, 100, 0, 0, 0, 0, 0, 'Injured Amani'),
(236518, 0, 0, 'I will make de Twilight''s Blade pay!', 12, 0, 100, 0, 0, 0, 0, 0, 'Demoralized Defender'),
(236518, 0, 1, 'Don''t you think dis makes us friends.', 12, 0, 100, 0, 0, 0, 0, 0, 'Demoralized Defender'),
(236518, 0, 2, 'Yes, ha ha! It take more then dat to keep an Amani down!', 12, 0, 100, 0, 0, 0, 0, 0, 'Demoralized Defender'),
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
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (236518, 236519, 236659, 236546, 236550, 236562, 236576, 236578, 236579, 236580, 236581, 244744);
DELETE FROM `smart_scripts` WHERE (`source_type` = 5 AND `entryorguid` IN (86712, 86715, 86717, 86718, 86721, 86722, 86723)) OR (`source_type` = 12 AND `entryorguid` BETWEEN 99880020 AND 99880024);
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
(86717, 5, 0, 0, '', 47, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 978598, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Show Us Your Worth - On accepted - Liadrin, Zul''jarra and Zul''jan speak'),
(86717, 5, 1, 0, '', 49, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 982620, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Show Us Your Worth - On completion - Mor''duun speaks'),
(86718, 5, 0, 0, '', 49, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 982621, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Bled - On completion - Mor''duun speaks'),
(99880020, 12, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 982357, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Important Amani, Talonstrike Terrace - On unit enter - Zul''jan speaks to his uncle'),
(236518, 0, 0, 1, '', 8, 0, 100, 0, 1223258, 0, 0, 0, 0, '', 33, 236518, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Demoralized Defender - On Spellhit ''Offering Weapon'' - Quest credit'),
(236518, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 83, 16777216, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Demoralized Defender - On link - Remove the spell click'),
(236518, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 91, 8, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Demoralized Defender - On link - Stand up'),
(236518, 0, 3, 4, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 124, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Demoralized Defender - On link - Take the weapon'),
(236518, 0, 4, 5, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 66, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Demoralized Defender - On link - Face the player'),
(236518, 0, 5, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 67, 1, 2500, 3000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Demoralized Defender - On link - Wait'),
(236518, 0, 6, 7, '', 59, 0, 100, 0, 1, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Demoralized Defender - On timed event - Talk'),
(236518, 0, 7, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 6000, 30, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Demoralized Defender - On link - Despawn, respawn in half a minute'),
(236518, 0, 8, 0, '', 11, 0, 100, 0, 0, 0, 0, 0, 0, '', 82, 16777216, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Demoralized Defender - On Respawn - Add the spell click'),
(236659, 0, 0, 1, '', 62, 0, 100, 0, 10236659, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Zul''jarra - On gossip option 0 - Close gossip'),
(236659, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 134, 1277528, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Zul''jarra - On link - The player casts ''Play Conversation'''),
(236659, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 987586, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Zul''jarra - On link - The council speaks'),
(236659, 0, 3, 4, '', 62, 0, 100, 0, 10236659, 1, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Zul''jarra - On gossip option 1 - Close gossip'),
(236659, 0, 4, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 134, 1277529, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Zul''jarra - On link - The player casts ''Skip Conversation'''),
(86721, 5, 0, 0, '', 47, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 982361, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Everything We Worked For - On accepted - Zul''jan and Kinduru argue'),
(86712, 5, 1, 0, '', 47, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 979953, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'The Amani Stand Strong - On accepted as the last of the three - Zul''jarra and Zul''jan speak'),
(86715, 5, 1, 0, '', 47, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 979953, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Rituals Cut Short - On accepted as the last of the three - Zul''jarra and Zul''jan speak'),
(86718, 5, 1, 0, '', 47, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 979953, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Twilight Bled - On accepted as the last of the three - Zul''jarra and Zul''jan speak'),
(86722, 5, 0, 0, '', 47, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 984928, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Heart of the Amani - On accepted - Liadrin and Zul''jarra speak'),
(86723, 5, 0, 0, '', 47, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 979094, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Isolation - On accepted - Zul''jarra speaks'),
(99880021, 12, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 982404, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Everything We Worked For, the huge pile - On unit enter - Zul''jan calls for help'),
(99880022, 12, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 982824, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'The Amani Stand Strong, Altar of Malacrass - On unit enter - Zul''jarra and Torundo speak'),
(99880023, 12, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 982585, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Heart of the Amani, Amani''Zar Village - On unit enter - Zul''jarra speaks'),
(99880024, 12, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 982588, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Isolation, Zari Lodge - On unit enter - Zul''jan speaks');

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 22 AND `SourceId` = 12 AND `SourceEntry` BETWEEN 99880020 AND 99880024) OR (`SourceTypeOrReferenceId` = 22 AND `SourceId` = 5 AND `SourceEntry` IN (86712, 86715, 86718)) OR
 (`SourceTypeOrReferenceId` = 18 AND `SourceGroup` IN (236518, 245196)) OR (`SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 10236659);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(18, 245196, 250404, 0, 0, 47, 0, 86717, 8, 0, 0, 'Injured Amani - Evacuating while Show Us Your Worth is in progress'),
(22, 1, 99880020, 12, 0, 48, 0, 458882, 0, 1, 0, 'Talonstrike Terrace - Elder Doru was told to evacuate'),
(22, 1, 99880020, 12, 0, 48, 0, 458883, 0, 1, 0, 'Talonstrike Terrace - Torundo the Grizzled was told to evacuate'),
(22, 1, 99880020, 12, 0, 48, 0, 458884, 0, 0, 0, 'Talonstrike Terrace - Loa Speaker Kinduru was not told to evacuate'),
(18, 236518, 1223258, 0, 0, 47, 0, 86712, 8, 0, 0, 'Demoralized Defender - Offering Weapon while The Amani Stand Strong is in progress'),
(15, 10236659, 0, 0, 0, 47, 0, 86723, 8, 0, 0, 'Zul''jarra - Option 0 while Isolation is in progress'),
(15, 10236659, 1, 0, 0, 47, 0, 86723, 8, 0, 0, 'Zul''jarra - Option 1 while Isolation is in progress'),
(22, 2, 86712, 5, 0, 47, 0, 86715, 74, 0, 0, 'The Amani Stand Strong - On accepted - Rituals Cut Short was taken before'),
(22, 2, 86712, 5, 0, 47, 0, 86718, 74, 0, 0, 'The Amani Stand Strong - On accepted - Twilight Bled was taken before'),
(22, 2, 86715, 5, 0, 47, 0, 86712, 74, 0, 0, 'Rituals Cut Short - On accepted - The Amani Stand Strong was taken before'),
(22, 2, 86715, 5, 0, 47, 0, 86718, 74, 0, 0, 'Rituals Cut Short - On accepted - Twilight Bled was taken before'),
(22, 2, 86718, 5, 0, 47, 0, 86712, 74, 0, 0, 'Twilight Bled - On accepted - The Amani Stand Strong was taken before'),
(22, 2, 86718, 5, 0, 47, 0, 86715, 74, 0, 0, 'Twilight Bled - On accepted - Rituals Cut Short was taken before'),
(22, 1, 99880021, 12, 0, 47, 0, 86721, 8, 0, 0, 'The huge pile - Everything We Worked For is in progress'),
(22, 1, 99880021, 12, 0, 48, 0, 459162, 0, 4, 0, 'The huge pile - the four small fires are out'),
(22, 1, 99880022, 12, 0, 47, 0, 86712, 2, 0, 0, 'Altar of Malacrass - The Amani Stand Strong is ready to turn in'),
(22, 1, 99880022, 12, 0, 47, 0, 86715, 2, 0, 0, 'Altar of Malacrass - Rituals Cut Short is ready to turn in'),
(22, 1, 99880022, 12, 0, 47, 0, 86718, 2, 0, 0, 'Altar of Malacrass - Twilight Bled is ready to turn in'),
(22, 1, 99880023, 12, 0, 47, 0, 86722, 10, 0, 0, 'Amani''Zar Village - Heart of the Amani is taken'),
(22, 1, 99880024, 12, 0, 47, 0, 86723, 8, 0, 0, 'Zari Lodge - Isolation is in progress');

-- Zul'jan pleads with his uncle, calls for help at the burning pile and berates the council, and his sister speaks at the altar and the
-- village, as the player comes near. The radii are estimates.
DELETE FROM `areatrigger` WHERE `SpawnId` BETWEEN 99880020 AND 99880024;
DELETE FROM `areatrigger_create_properties` WHERE `Id` BETWEEN 99880020 AND 99880024 AND `IsCustom` = 1;
DELETE FROM `areatrigger_template` WHERE `Id` BETWEEN 99880020 AND 99880024 AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(99880020, 1, 0, 0, 0, 0),
(99880021, 1, 0, 0, 0, 0),
(99880022, 1, 0, 0, 0, 0),
(99880023, 1, 0, 0, 0, 0),
(99880024, 1, 0, 0, 0, 0);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99880020, 1, 99880020, 1, 0, -1, 0, 15, 15, 'SmartAreaTriggerAI'),
(99880021, 1, 99880021, 1, 0, -1, 0, 28, 28, 'SmartAreaTriggerAI'),
(99880022, 1, 99880022, 1, 0, -1, 0, 30, 30, 'SmartAreaTriggerAI'),
(99880023, 1, 99880023, 1, 0, -1, 0, 30, 30, 'SmartAreaTriggerAI'),
(99880024, 1, 99880024, 1, 0, -1, 0, 48, 48, 'SmartAreaTriggerAI');
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99880020, 99880020, 1, 0, '0', 5326, -6114, 255.80, 0, 'SmartAreaTriggerAI', 'Important Amani - near Loa Speaker Kinduru'),
(99880021, 99880021, 1, 0, '0', 4713, -6206, 184.65, 0, 'SmartAreaTriggerAI', 'Everything We Worked For - near the huge lightwood pile'),
(99880022, 99880022, 1, 0, '0', 5056, -6590, 218.65, 0, 'SmartAreaTriggerAI', 'The Amani Stand Strong - near the Altar of Malacrass'),
(99880023, 99880023, 1, 0, '0', 4311, -7459, 153.58, 0, 'SmartAreaTriggerAI', 'Heart of the Amani - near the entrance to Amani''Zar Village'),
(99880024, 99880024, 1, 0, '0', 4390, -7735, 195.34, 0, 'SmartAreaTriggerAI', 'Isolation - near the council of Zari Lodge');

-- The dialogue. The texts and their chains are the client's ConversationLine rows; a conversation id is the id of its first line + 900000,
-- as the client data holds no conversation ids for these lines. Lady Liadrin's portrait camera is the one her other lines use; 119 frames
-- the head of Zul'jarra and Elder Doru, 1117 those of Zul'jan, Torundo and Kinduru, 1080 that of Mor'duun.
DELETE FROM `conversation_template` WHERE `Id` IN (978598, 978617, 978618, 978619, 982357, 982359, 982360, 982620, 982621, 984643, 979094, 979953, 982361, 982404, 982585, 982588, 982824, 984928, 987586);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (978598, 978617, 978618, 978619, 982357, 982359, 982360, 982620, 982621, 984643, 979094, 979953, 982361, 982404, 982585, 982588, 982824, 984928, 987586);
DELETE FROM `conversation_line_template` WHERE `Id` IN (78598, 78599, 84221, 78617, 78618, 82817, 78619, 81533, 82357, 82358, 82359, 82360, 82620, 82621, 84643, 79094, 79951, 79953, 81653, 82361, 82363, 82404, 82585, 82588, 82683, 82824, 84927, 84928, 87586, 87587, 87588, 87589, 87590, 87591, 87592, 87593, 87594, 87595, 87596, 87597, 87598);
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
(984643, 84643, 0, 0, '', 0),
(979094, 79094, 0, 0, '', 0),
(979953, 79953, 0, 0, '', 0),
(982361, 82361, 0, 0, '', 0),
(982404, 82404, 0, 0, '', 0),
(982585, 82585, 0, 0, '', 0),
(982588, 82588, 0, 0, '', 0),
(982824, 82824, 0, 0, '', 0),
(984928, 84928, 0, 0, '', 0),
(987586, 87586, 0, 0, 'conversation_atalaman_council', 0);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(78598, 1894, 0, 0, 0, 0),
(78599, 119, 1, 0, 0, 0),
(84221, 1117, 2, 0, 0, 0),
(78617, 119, 0, 0, 0, 0),
(78618, 1117, 0, 0, 0, 0),
(82817, 1117, 0, 0, 0, 0),
(78619, 1117, 0, 0, 0, 0),
(81533, 1117, 1, 0, 0, 0),
(82357, 1117, 0, 0, 0, 0),
(82358, 1117, 1, 0, 0, 0),
(82359, 1117, 0, 0, 0, 0),
(82360, 1117, 0, 0, 0, 0),
(82620, 1080, 0, 0, 1, 0),
(82621, 1080, 0, 0, 1, 0),
(84643, 1080, 0, 0, 1, 0),
(79094, 119, 0, 0, 0, 0),
(79953, 119, 0, 0, 0, 0),
(79951, 1117, 1, 0, 0, 0),
(82361, 1117, 0, 0, 0, 0),
(81653, 1117, 1, 0, 0, 0),
(82363, 1117, 0, 0, 2, 0),
(82404, 1117, 0, 0, 0, 0),
(82585, 119, 0, 0, 0, 0),
(82588, 1117, 0, 0, 0, 0),
(82824, 119, 0, 0, 0, 0),
(82683, 1117, 1, 0, 0, 0),
(84928, 1894, 0, 0, 0, 0),
(84927, 119, 1, 0, 0, 0),
(87586, 119, 0, 0, 0, 0),
(87587, 1117, 1, 0, 0, 0),
(87588, 0, 2, 0, 0, 0),
(87589, 119, 0, 0, 0, 0),
(87590, 1117, 3, 0, 0, 0),
(87591, 0, 4, 0, 0, 0),
(87592, 0, 5, 0, 0, 0),
(87593, 1894, 6, 0, 0, 0),
(87594, 1894, 6, 0, 0, 0),
(87595, 1117, 3, 0, 0, 0),
(87596, 1117, 1, 0, 0, 0),
(87597, 119, 0, 0, 0, 0),
(87598, 119, 0, 0, 0, 0);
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
-- These speakers stand near the player: the actor is the creature itself, by its spawn.
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(979094, 0, 99402040, 0, 0, 0, 0, 0, 0),
(979953, 0, 99482251, 0, 0, 0, 0, 0, 0),
(979953, 0, 99482250, 1, 0, 0, 0, 0, 0),
(982361, 0, 99482249, 0, 0, 0, 0, 0, 0),
(982361, 0, 99886002, 1, 0, 0, 0, 0, 0),
(982404, 0, 99482250, 0, 0, 0, 0, 0, 0),
(982585, 0, 99402040, 0, 0, 0, 0, 0, 0),
(982588, 0, 99930131, 0, 0, 0, 0, 0, 0),
(982824, 0, 99402037, 0, 0, 0, 0, 0, 0),
(982824, 0, 99482863, 1, 0, 0, 0, 0, 0),
(984928, 0, 99402036, 0, 0, 0, 0, 0, 0),
(984928, 0, 99402039, 1, 0, 0, 0, 0, 0),
(987586, 0, 99889000, 0, 0, 0, 0, 0, 0),
(987586, 0, 99930131, 1, 0, 0, 0, 0, 0),
(987586, 0, 99930132, 2, 0, 0, 0, 0, 0),
(987586, 0, 99482447, 3, 0, 0, 0, 0, 0),
(987586, 0, 99930133, 4, 0, 0, 0, 0, 0),
(987586, 0, 99930135, 5, 0, 0, 0, 0, 0),
(987586, 0, 99930137, 6, 0, 0, 0, 0, 0);

-- Mor'duun mocks the player once the ritualists are dead; Zul'jan doubts his uncle over the searched belongings; the staff is found.
DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (457321, 462017, 461615);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `ConversationID`, `UpdatePhaseShift`, `UpdateZoneAuras`) VALUES
(457321, 984643, 0, 0),
(462017, 982360, 0, 0),
(461615, 982359, 0, 0);

-- Spawns: points seen in the area (Wowhead) and the quest's own point for Benvis Bladespatter; heights are the ground's. Facings,
-- wandering and respawn times are estimates. The Demoralized Defenders kneel where a retail video's player armed them and at the points of
-- the quest's own area and the guides; the council's places round the fire of Zari Lodge are read off the same video.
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
(99930088, 244744, 0, '0', 1, 4846.00, -6236.00, 195.31, 0.51, 90, 0, NULL, 0),
(99930100, 236518, 0, '0', 0, 4763.00, -6239.00, 185.63, 0.40, 30, 0, NULL, 0),
(99930101, 236518, 0, '0', 0, 4724.00, -6272.00, 182.18, 2.90, 30, 0, NULL, 0),
(99930102, 236518, 0, '0', 0, 4723.00, -6338.00, 182.30, 5.10, 30, 0, NULL, 0),
(99930103, 236518, 0, '0', 0, 4758.00, -6322.00, 181.49, 1.80, 30, 0, NULL, 0),
(99930104, 236518, 0, '0', 0, 4797.00, -6308.00, 184.49, 3.70, 30, 0, NULL, 0),
(99930105, 236518, 0, '0', 0, 4770.00, -6369.00, 180.85, 0.90, 30, 0, NULL, 0),
(99930106, 236518, 0, '0', 0, 4710.00, -6420.00, 185.33, 4.40, 30, 0, NULL, 0),
(99930107, 236518, 0, '0', 0, 4801.00, -6410.00, 182.43, 2.20, 30, 0, NULL, 0),
(99930108, 236518, 0, '0', 0, 4744.00, -6429.00, 181.05, 5.80, 30, 0, NULL, 0),
(99930109, 236518, 0, '0', 0, 4825.00, -6406.00, 180.71, 1.20, 30, 0, NULL, 0),
(99930110, 236518, 0, '0', 0, 4877.00, -6409.00, 182.45, 3.10, 30, 0, NULL, 0),
(99930111, 236518, 0, '0', 0, 4919.00, -6420.00, 183.46, 0.40, 30, 0, NULL, 0),
(99930112, 236518, 0, '0', 0, 4920.00, -6350.00, 185.62, 2.90, 30, 0, NULL, 0),
(99930113, 236518, 0, '0', 0, 4855.00, -6275.00, 194.40, 5.10, 30, 0, NULL, 0),
(99930114, 236518, 0, '0', 0, 4835.00, -6454.00, 183.94, 1.80, 30, 0, NULL, 0),
(99930115, 236518, 0, '0', 0, 4798.00, -6445.00, 181.07, 3.70, 30, 0, NULL, 0),
(99930116, 236518, 0, '0', 0, 4857.00, -6450.00, 182.49, 0.90, 30, 0, NULL, 0),
(99930117, 236518, 0, '0', 0, 4989.00, -6371.00, 181.42, 4.40, 30, 0, NULL, 0),
(99930118, 236518, 0, '0', 0, 4821.00, -6372.00, 197.36, 2.20, 30, 0, NULL, 0),
(99930119, 236518, 0, '0', 0, 4820.00, -6388.00, 198.02, 5.80, 30, 0, NULL, 0),
(99930131, 258731, 0, '0', 1, 4388.90, -7740.30, 195.38, 1.56, 300, 0, NULL, 0),
(99930132, 258691, 0, '0', 0, 4383.00, -7738.00, 195.70, 0.64, 300, 0, NULL, 0),
(99930133, 258689, 0, '0', 0, 4385.60, -7738.30, 195.28, 0.95, 300, 0, NULL, 0),
(99930134, 241893, 0, '0', 1, 4384.40, -7740.80, 195.39, 1.01, 300, 0, NULL, 0),
(99930135, 258694, 0, '0', 0, 4392.80, -7730.20, 195.65, 3.86, 300, 0, NULL, 0),
(99930136, 253382, 0, '0', 0, 4379.60, -7736.40, 196.07, 0.30, 300, 0, NULL, 0),
(99930137, 236615, 0, '0', 1, 4384.10, -7731.70, 195.17, 5.93, 300, 0, NULL, 0);

-- A broken banner or weapon rack goes away for the player who broke it.
UPDATE `gameobject_template` SET `ScriptName` = 'go_atalaman_twilight_breakable' WHERE `entry` IN (506539, 506541);

-- The banners and weapon racks a player breaks, back after a minute (an estimate), and two more of the belongings to search.
-- The burning lightwood piles lie at the points of the quest's own objectives.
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
(99930024, 506504, 0, '0', 5325.70, -6127.00, 255.80, 3.88, 0.9326150, -0.3608729, 60, 255, 1),
(99930025, 536906, 0, '0', 4928.00, -6111.00, 192.02, 1.30, 0.6051864, 0.7960838, 60, 255, 1),
(99930026, 536906, 0, '0', 4910.00, -6203.00, 195.17, 0.30, 0.1494381, 0.9887711, 60, 255, 1),
(99930027, 536906, 0, '0', 4841.00, -6222.00, 224.13, 2.00, 0.8414710, 0.5403023, 60, 255, 1),
(99930028, 536906, 0, '0', 4756.00, -6133.00, 185.94, 0.80, 0.3894183, 0.9210610, 60, 255, 1),
(99930029, 536910, 0, '0', 4713.00, -6206.00, 184.65, 5.60, 0.3349882, -0.9422223, 60, 255, 1);

-- Each pile is tracked for its own player: it burns until that player has stamped on it and lies without flames from then on. The
-- tracking id of the huge pile is the one the quest's map marker names; the ids of the others and the flame visual are our own choice.
UPDATE `gameobject_template` SET `ScriptName` = 'go_atalaman_lightwood_pile' WHERE `entry` IN (536906, 536910);
DELETE FROM `spawn_tracking_template` WHERE `SpawnTrackingId` IN (99930025, 99930026, 99930027, 99930028, 2805370);
INSERT INTO `spawn_tracking_template` (`SpawnTrackingId`, `MapId`) VALUES
(99930025, 0),
(99930026, 0),
(99930027, 0),
(99930028, 0),
(2805370, 0);
DELETE FROM `spawn_tracking_quest_objective` WHERE `SpawnTrackingId` IN (99930025, 99930026, 99930027, 99930028, 2805370);
INSERT INTO `spawn_tracking_quest_objective` (`SpawnTrackingId`, `QuestObjectiveId`) VALUES
(99930025, 459162),
(99930026, 459162),
(99930027, 459162),
(99930028, 459162),
(2805370, 461558);
DELETE FROM `spawn_tracking` WHERE `SpawnTrackingId` IN (99930025, 99930026, 99930027, 99930028, 2805370);
INSERT INTO `spawn_tracking` (`SpawnTrackingId`, `SpawnType`, `SpawnId`, `QuestObjectiveIds`) VALUES
(99930025, 1, 99930025, '459162'),
(99930026, 1, 99930026, '459162'),
(99930027, 1, 99930027, '459162'),
(99930028, 1, 99930028, '459162'),
(2805370, 1, 99930029, '461558');
DELETE FROM `spawn_tracking_state` WHERE `SpawnType` = 1 AND `SpawnId` BETWEEN 99930025 AND 99930029;
INSERT INTO `spawn_tracking_state` (`SpawnType`, `SpawnId`, `State`, `Visible`, `StateSpellVisualId`) VALUES
(1, 99930025, 0, 1, 82053),
(1, 99930025, 1, 1, 82053),
(1, 99930025, 2, 1, NULL),
(1, 99930026, 0, 1, 82053),
(1, 99930026, 1, 1, 82053),
(1, 99930026, 2, 1, NULL),
(1, 99930027, 0, 1, 82053),
(1, 99930027, 1, 1, 82053),
(1, 99930027, 2, 1, NULL),
(1, 99930028, 0, 1, 82053),
(1, 99930028, 1, 1, 82053),
(1, 99930028, 2, 1, NULL),
(1, 99930029, 0, 1, 82053),
(1, 99930029, 1, 1, 82053),
(1, 99930029, 2, 1, NULL);
