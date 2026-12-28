-- Harandar, Trials of the Shul'ka: As Her Voice Goes Silent. The two wards, and the Ritual of Severing that En'liahn's option starts.
-- The client's spell 1237351 is the ritual: its summons are the vehicle the player throws Shul'ka Warding from, an unconscious En'liahn and
-- fifteen manifestations of the rift, all of them for that player alone, so rituals go on side by side at the same place. The option itself
-- and its conditions are rows of the Midnight quest talks file.
-- Sources: the summoned creatures, their number and order, the vehicle's spell and the label's credit are the client's spells; the wards'
-- points are the quest guides'; the creatures' health is the reference data's. Estimates: the vehicle id (a fixed one with a spell bar), the
-- places of the vehicle and of the manifestations (north of En'liahn, where the guides send the player), their damage and level scaling, and
-- the 3 s between two of them.
UPDATE `creature_template` SET `VehicleId` = 9192, `ScriptName` = 'npc_harandar_ritual_of_severing' WHERE `entry` = 245189;
UPDATE `creature_template` SET `faction` = 250, `ScriptName` = 'npc_harandar_ritual_enliahn' WHERE `entry` = 245251;
UPDATE `creature_template` SET `faction` = 14, `KillCredit1` = 245236, `ScriptName` = 'npc_harandar_ritual_manifestation' WHERE `entry` IN (245206, 245209, 245212, 245213);
UPDATE `creature_template` SET `flags_extra` = 128 WHERE `entry` = 245184;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 4283 WHERE `Entry` IN (245189, 245206, 245209, 245212, 245213, 245251) AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `DamageModifier` = 0.1 WHERE `Entry` IN (245206, 245209, 245212, 245213) AND `DifficultyID` = 0;

DELETE FROM `creature_template_spell` WHERE `CreatureID` = 245189;
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`) VALUES
(245189, 0, 1237583);

-- The wards; the places of the vehicle and of the manifestations.
DELETE FROM `creature` WHERE `guid` BETWEEN 99910700 AND 99910717;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `npcflag`, `spawntimesecs`, `ScriptName`) VALUES
(99910700, 245168, 2694, 15355, '0', -605.149, -1192.53, 696.6, 0.2, 16777216, 300, 'npc_harandar_ritual_shulka_ward'),
(99910701, 245168, 2694, 15355, '0', -605.654, -1177.38, 696.1, 6.1, 16777216, 300, 'npc_harandar_ritual_shulka_ward'),
(99910702, 245184, 2694, 15355, '0', -610.5, -1185, 696.9, 0, NULL, 300, ''),
(99910703, 245184, 2694, 15355, '0', -567, -1182, 695.9, 3.1, NULL, 300, ''),
(99910704, 245184, 2694, 15355, '0', -568, -1190, 695.9, 3.1, NULL, 300, ''),
(99910705, 245184, 2694, 15355, '0', -567, -1174, 695.9, 3.1, NULL, 300, ''),
(99910706, 245184, 2694, 15355, '0', -570, -1198, 695.9, 3.1, NULL, 300, ''),
(99910707, 245184, 2694, 15355, '0', -570, -1166, 696.0, 3.1, NULL, 300, ''),
(99910708, 245184, 2694, 15355, '0', -565, -1186, 695.9, 3.1, NULL, 300, ''),
(99910709, 245184, 2694, 15355, '0', -565, -1178, 695.9, 3.1, NULL, 300, ''),
(99910710, 245184, 2694, 15355, '0', -566, -1194, 695.9, 3.1, NULL, 300, ''),
(99910711, 245184, 2694, 15355, '0', -560, -1182, 695.9, 3.1, NULL, 300, ''),
(99910712, 245184, 2694, 15355, '0', -561, -1190, 695.9, 3.1, NULL, 300, ''),
(99910713, 245184, 2694, 15355, '0', -561, -1174, 695.9, 3.1, NULL, 300, ''),
(99910714, 245184, 2694, 15355, '0', -563, -1200, 695.9, 3.1, NULL, 300, ''),
(99910715, 245184, 2694, 15355, '0', -563, -1164, 696.3, 3.1, NULL, 300, ''),
(99910716, 245184, 2694, 15355, '0', -559, -1186, 695.9, 3.1, NULL, 300, ''),
(99910717, 245184, 2694, 15355, '0', -559, -1178, 695.9, 3.1, NULL, 300, '');

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 245168;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(245168, 1227664, 0, 0);

DELETE FROM `spell_target_position` WHERE `ID` = 1237658;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1237658, 0, 0, 2694, -613.731, -1189.5, 697.2, 0);

-- The ritual is not saved: a player who logs in again starts it anew.
DELETE FROM `spell_custom_attr` WHERE `entry` = 1237351;
INSERT INTO `spell_custom_attr` (`entry`, `attributes`) VALUES
(1237351, 16777216);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` IN (1237350, 1237596, 1237612, 1237617, 1237619, 1237622, 1237637, 1237641, 1237644, 1237646, 1237648, 1237649, 1237650, 1237651, 1237653, 1237655, 1237583, 1237587);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 245168;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` = 244456;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 1237350, 0, 0, 51, 0, 5, 245184, 99910702, '', 0, 'Ritual of Severing: the vehicle''s place'),
(13, 1, 1237596, 0, 0, 51, 0, 5, 245184, 99910703, '', 0, 'Ritual of Severing: the place of a Coalesced Spirit'),
(13, 1, 1237612, 0, 0, 51, 0, 5, 245184, 99910704, '', 0, 'Ritual of Severing: the place of a Rift Shade'),
(13, 1, 1237617, 0, 0, 51, 0, 5, 245184, 99910705, '', 0, 'Ritual of Severing: the place of a Decaying Essence'),
(13, 1, 1237619, 0, 0, 51, 0, 5, 245184, 99910706, '', 0, 'Ritual of Severing: the place of a Aln Oozeling'),
(13, 1, 1237622, 0, 0, 51, 0, 5, 245184, 99910707, '', 0, 'Ritual of Severing: the place of a Aln Oozeling'),
(13, 1, 1237637, 0, 0, 51, 0, 5, 245184, 99910708, '', 0, 'Ritual of Severing: the place of a Coalesced Spirit'),
(13, 1, 1237641, 0, 0, 51, 0, 5, 245184, 99910709, '', 0, 'Ritual of Severing: the place of a Decaying Essence'),
(13, 1, 1237644, 0, 0, 51, 0, 5, 245184, 99910710, '', 0, 'Ritual of Severing: the place of a Aln Oozeling'),
(13, 1, 1237646, 0, 0, 51, 0, 5, 245184, 99910711, '', 0, 'Ritual of Severing: the place of a Rift Shade'),
(13, 1, 1237648, 0, 0, 51, 0, 5, 245184, 99910712, '', 0, 'Ritual of Severing: the place of a Coalesced Spirit'),
(13, 1, 1237649, 0, 0, 51, 0, 5, 245184, 99910713, '', 0, 'Ritual of Severing: the place of a Aln Oozeling'),
(13, 1, 1237650, 0, 0, 51, 0, 5, 245184, 99910714, '', 0, 'Ritual of Severing: the place of a Aln Oozeling'),
(13, 1, 1237651, 0, 0, 51, 0, 5, 245184, 99910715, '', 0, 'Ritual of Severing: the place of a Aln Oozeling'),
(13, 1, 1237653, 0, 0, 51, 0, 5, 245184, 99910716, '', 0, 'Ritual of Severing: the place of a Decaying Essence'),
(13, 1, 1237655, 0, 0, 51, 0, 5, 245184, 99910717, '', 0, 'Ritual of Severing: the place of a Rift Shade'),
(13, 1, 1237583, 0, 0, 51, 0, 5, 245206, 0, '', 0, 'Shul''ka Warding hits the ritual''s Coalesced Spirit'),
(13, 1, 1237583, 0, 1, 51, 0, 5, 245209, 0, '', 0, 'Shul''ka Warding hits the ritual''s Decaying Essence'),
(13, 1, 1237583, 0, 2, 51, 0, 5, 245212, 0, '', 0, 'Shul''ka Warding hits the ritual''s Aln Oozeling'),
(13, 1, 1237583, 0, 3, 51, 0, 5, 245213, 0, '', 0, 'Shul''ka Warding hits the ritual''s Rift Shade'),
(13, 1, 1237587, 0, 0, 51, 0, 5, 245206, 0, '', 0, 'Shul''ka Warding hits the ritual''s Coalesced Spirit'),
(13, 1, 1237587, 0, 1, 51, 0, 5, 245209, 0, '', 0, 'Shul''ka Warding hits the ritual''s Decaying Essence'),
(13, 1, 1237587, 0, 2, 51, 0, 5, 245212, 0, '', 0, 'Shul''ka Warding hits the ritual''s Aln Oozeling'),
(13, 1, 1237587, 0, 3, 51, 0, 5, 245213, 0, '', 0, 'Shul''ka Warding hits the ritual''s Rift Shade'),
(18, 245168, 1227664, 0, 0, 47, 0, 90832, 8, 0, '', 0, 'Shul''ka Ward spell click: quest 90832 incomplete'),
(18, 245168, 1227664, 0, 0, 48, 0, 461937, 0, 2, '', 1, 'Shul''ka Ward spell click: a ward is still to be placed'),
(32, 5, 244456, 0, 0, 1, 0, 1237351, 1, 0, '', 1, 'En''liahn stands at the ritual site unless the player''s ritual shows him enduring it');

-- Before the ritual: "Whatever happens, thank you for kindness".
DELETE FROM `npc_text` WHERE `ID` = 16777380;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(16777380, 1, 289887);

-- After it En'liahn runs off to Morta'ka. The texts are the client's ConversationLine rows; a conversation id is the id of its first line + 900000.
DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` = 461939;
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `ConversationID`) VALUES
(461939, 982316);
DELETE FROM `conversation_template` WHERE `Id` = 982316;
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(982316, 82316, 0, 0, 'conversation_harandar_foundation_of_aln', 0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (82316, 82317);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(82316, 0, 0, 0, 0, 0),
(82317, 0, 1, 0, 0, 0);
DELETE FROM `conversation_actors` WHERE `ConversationId` = 982316;
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(982316, 0, 0, 0, 244456, 129527, 0, 0, 0),
(982316, 0, 0, 1, 244455, 137497, 0, 0, 0);
