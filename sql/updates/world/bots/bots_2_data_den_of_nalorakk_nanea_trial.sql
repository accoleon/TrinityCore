-- Den of Nalorakk (map 2825): Loa Speaker Nanea's trial abilities and the Bonded Beasttamer's Reposition (Mythic+ logs).
-- Nanea 244889 (npc_den_of_nalorakk_loa_speaker_nanea): Earthquake 1296722 picks two players (spell_den_of_nalorakk_earthquake),
-- each gets Earthquake 1247366: areatrigger 38933 (30 s) that gives the players inside Earthquake 1247367
-- (at_den_of_nalorakk_earthquake). Volatile Totem 1309925 summons three Volatile Totems 272074 (1309924) on places of the arena
-- (spell_den_of_nalorakk_volatile_totem); the totem's periodic aura 1309932 has no trigger spell in its data and sends Volatile
-- Flames 1309931 every 2.5 s (spell_den_of_nalorakk_volatile_flames).
-- Volatile Totem 272074: rooted, Volatile Flames from its summon; level and health from Nanea's content tuning. Area damage does not
-- reach it (creature_immunities 1771, Immune to AoE): in the Mythic+ logs no area ability cast within 6 yd of one strikes it.
-- Bonded Beasttamer 245145: Reposition 1266207 (jump beside a random player, then Shoot 1246847): first 0.0/26.6/41.3 s,
-- every 20.3/26.7/70.4 s (min/median/p90, mythic+ logs n 72 units / 83 casts).

DELETE FROM `areatrigger_create_properties` WHERE `Id`=38933;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(38933, 0, 38933, 0, 6, 6, 'at_den_of_nalorakk_earthquake');

DELETE FROM `areatrigger_template` WHERE `Id`=38933;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(38933, 0);

UPDATE `creature_template` SET `faction`=16, `CreatureImmunitiesId`=1771, `ScriptName`='npc_den_of_nalorakk_volatile_totem' WHERE `entry`=272074;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=272074;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`) VALUES
(272074, 0, 3906, 0.1, 355803, 18874440, 16);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1296722, 1309925, 1309932);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1296722, 'spell_den_of_nalorakk_earthquake'),
(1309925, 'spell_den_of_nalorakk_volatile_totem'),
(1309932, 'spell_den_of_nalorakk_volatile_flames');
