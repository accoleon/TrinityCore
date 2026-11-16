-- Quest 26320 "A Vision of the Past" (Westfall): the Incense Burner's vision in the Deadmines.
--
-- Item 58147 (the quest's StartItem) casts 79586 "Vision of the Past": spell focus 1673 within the
-- Deadmines area (RequiredAreasID group 2662 = area 1581). 79586 summons 42693 "Vision of the Past"
-- (SummonProperties 827, Control 4 = vehicle) and makes the caster ride it with 79587 (control vehicle,
-- screen effect 765, phase 231). The scene (npc_westfall_vision_of_the_past, zone_westfall.cpp): Ironclad
-- Cove five years ago - Edwin VanCleef 639 killed by the Alliance Warrior/Rogue/Hunter/Mage/Priest
-- 42699-42703, young Vanessa VanCleef 42371 at the body, 79620 (SPELL_EFFECT_QUEST_COMPLETE 26320) on the
-- passenger, back at the entrance.
--
-- Missing here: the focus object 204039 "Entrance of the Deadmines" (type 8, Data0 1673, Data1 30 yd) had
-- no spawn; 42693 had VehicleId 0 and no vehicle_template (client Vehicle 916, seat 8111); no creature_text
-- for 42693, 42699, 42371 (BroadcastText 42864, 42593, 42594, 42602, 42603, 42604); no combat AI for
-- 42699-42703. Edwin VanCleef 639 has no spawn on any map (only this vision summons him): he gets the
-- vision's Defias faction 1771 (FactionTemplate: enemy of 1770, the adventurers' faction) and a
-- difficulty 1 row (map 36 normal). Idempotent.

-- 204039 Entrance of the Deadmines: the spell focus at the entrance (safe loc 3598 -14.57,-385.48,62.46)
DELETE FROM `gameobject` WHERE `guid` = 99307670;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99307670, 204039, 36, 1581, 1581, '1,2', 0, 0, 0, -1, -14.8352, -386.401, 62.7048, 4.90635, 0, 0, -0.635317, 0.772252, 300, 255, 1, '', NULL, 0);

-- 42693 Vision of the Past: vehicle 916 + the scene script
UPDATE `creature_template` SET `VehicleId` = 916, `ScriptName` = 'npc_westfall_vision_of_the_past', `AIName` = '' WHERE `entry` = 42693;
DELETE FROM `vehicle_template` WHERE `creatureId` = 42693;
INSERT INTO `vehicle_template` (`creatureId`, `despawnDelayMs`, `Pitch`, `CustomFlags`) VALUES
(42693, 0, NULL, 0);

-- 639 Edwin VanCleef: the vision's Defias faction, and his normal-dungeon tuning (Deadmines content tuning 202)
UPDATE `creature_template` SET `faction` = 1771 WHERE `entry` = 639;
DELETE FROM `creature_template_difficulty` WHERE `Entry` = 639 AND `DifficultyID` = 1;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `LevelScalingDeltaMin`, `LevelScalingDeltaMax`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`, `TypeFlags3`, `LootID`, `PickPocketLootID`, `SkinLootID`, `GoldMin`, `GoldMax`, `StaticFlags1`, `StaticFlags2`, `StaticFlags3`, `StaticFlags4`, `StaticFlags5`, `StaticFlags6`, `StaticFlags7`, `StaticFlags8`, `VerifiedBuild`) VALUES
(639, 1, 2, 2, 202, 0, 4, 1, 1, 1, 442, 2097256, 128, 0, 0, 0, 0, 0, 0, 524288, 0, 0, 0, 0, 0, 0, 0, 0);

-- Texts (BroadcastText from the client's hotfixes broadcast_text)
DELETE FROM `creature_text` WHERE `CreatureID` IN (42693, 42699, 42371);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(42693, 0, 0, '|cFF768EBDFive years ago, in the heart of the Deadmines...|r |TInterface\\QuestFrame\\UI-QUESTLOG-BOOKICON.BLP:32|t', 42, 0, 100, 0, 0, 0, 0, 42864, 0, 'Vision of the Past - to the passenger'),
(42699, 0, 0, 'There''s nowhere left to hide, VanCleef! The Defias are THROUGH!', 14, 7, 100, 22, 0, 0, 0, 42593, 0, 'Alliance Warrior - to Edwin VanCleef'),
(42699, 1, 0, 'We''re here to finish this! Face us, coward!', 14, 7, 100, 397, 0, 0, 0, 42594, 0, 'Alliance Warrior - to Edwin VanCleef'),
(42699, 2, 0, 'Victory for the Alliance! Glory to Stormwind!', 14, 7, 100, 5, 0, 0, 0, 42602, 0, 'Alliance Warrior - Edwin VanCleef dead'),
(42699, 3, 0, 'Let us return to Sentinel Hill, allies, and inform Gryan of VanCleef''s demise!', 12, 7, 100, 396, 0, 0, 0, 42603, 0, 'Alliance Warrior - leaving'),
(42371, 0, 0, 'Daddy...', 12, 7, 100, 0, 0, 0, 0, 42604, 0, 'Vanessa VanCleef - at Edwin VanCleef''s body');

-- 42699-42703 the five adventurers: combat SmartAI (in-combat timers; every spell is in the client's SpellName)
UPDATE `creature_template` SET `AIName` = 'SmartAI', `ScriptName` = '' WHERE `entry` IN (42699, 42700, 42701, 42702, 42703);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (42699, 42700, 42701, 42702, 42703) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(42699, 0, 0, 0, '', 0, 0, 100, 0, 2000, 4000, 7000, 9000, 0, '', 11, 8078, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Alliance Warrior - In Combat - Cast Thunderclap'),
(42700, 0, 0, 0, '', 0, 0, 100, 0, 3000, 5000, 6000, 9000, 0, '', 11, 15692, 0, 0, 0, 0, 0, 0, '', 2, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Alliance Rogue - In Combat - Cast Eviscerate'),
(42701, 0, 0, 0, '', 0, 0, 100, 0, 1000, 2000, 2500, 3500, 0, '', 11, 79610, 0, 0, 0, 0, 0, 0, '', 2, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Alliance Hunter - In Combat - Cast Shoot'),
(42701, 0, 1, 0, '', 0, 0, 100, 0, 3000, 5000, 6000, 8000, 0, '', 11, 78754, 0, 0, 0, 0, 0, 0, '', 2, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Alliance Hunter - In Combat - Cast Arcane Shot'),
(42702, 0, 0, 0, '', 0, 0, 100, 0, 0, 1000, 3000, 4000, 0, '', 11, 11921, 0, 0, 0, 0, 0, 0, '', 2, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Alliance Mage - In Combat - Cast Fireball'),
(42702, 0, 1, 0, '', 0, 0, 100, 0, 4000, 6000, 6000, 8000, 0, '', 11, 12675, 0, 0, 0, 0, 0, 0, '', 2, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Alliance Mage - In Combat - Cast Frostbolt'),
(42703, 0, 0, 0, '', 0, 0, 100, 0, 1000, 2000, 9000, 11000, 0, '', 11, 25058, 0, 0, 0, 0, 0, 0, '', 19, 42699, 40, 0, 0, '', 0, 0, 0, 0, 'Alliance Priest - In Combat - Cast Renew on Alliance Warrior'),
(42703, 0, 1, 0, '', 0, 0, 100, 0, 5000, 7000, 7000, 10000, 0, '', 11, 12039, 0, 0, 0, 0, 0, 0, '', 19, 42699, 40, 0, 0, '', 0, 0, 0, 0, 'Alliance Priest - In Combat - Cast Heal on Alliance Warrior');
