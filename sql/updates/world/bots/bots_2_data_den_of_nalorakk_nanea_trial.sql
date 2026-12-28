-- Den of Nalorakk (map 2825): Loa Speaker Nanea's trial abilities and the Bonded Beasttamer's Reposition (Mythic+ logs).
-- Nanea 244889 (npc_den_of_nalorakk_loa_speaker_nanea): Earthquake 1296722 picks two players (spell_den_of_nalorakk_earthquake),
-- each gets Earthquake 1247366: areatrigger 38933 (30 s) that gives the players inside Earthquake 1247367
-- (at_den_of_nalorakk_earthquake). Volatile Totem 1309925 summons three Volatile Totems 272074 (1309924) on three places
-- of her summon group 0 (spell_den_of_nalorakk_volatile_totem); the totem's periodic aura 1309932 has no trigger spell in its data and sends Volatile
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

-- The places of the Volatile Totems in Nalorakk's arena, from the totems of the stored Mythic+ logs. The bots carry Earthquake off them.
DELETE FROM `creature_summon_groups` WHERE `summonerId`=244889 AND `summonerType`=0 AND `groupId`=0;
INSERT INTO `creature_summon_groups` (`summonerId`, `summonerType`, `groupId`, `entry`, `position_x`, `position_y`, `position_z`, `orientation`, `summonType`, `summonTime`, `Comment`) VALUES
(244889, 0, 0, 272074, 4959.3, -4840.6, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4961.3, -4861.1, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4961.4, -4832.3, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4963.0, -4850.6, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4965.2, -4878.4, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4966.5, -4867.4, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4968.4, -4843.4, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4969.1, -4829.0, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4970.2, -4875.7, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4971.3, -4857.6, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4975.3, -4822.8, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4975.4, -4870.4, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4975.8, -4835.4, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4977.6, -4850.5, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4979.6, -4862.3, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4981.8, -4841.9, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4985.5, -4852.1, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4987.4, -4833.7, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4988.0, -4862.1, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4988.6, -4822.0, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4990.1, -4872.9, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4990.3, -4844.5, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4995.7, -4832.2, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4996.1, -4857.1, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4997.9, -4876.8, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4998.2, -4867.6, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4998.9, -4840.1, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 4999.2, -4823.3, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem'),
(244889, 0, 0, 272074, 5006.1, -4871.9, -23.4, 0, 8, 0, 'Loa Speaker Nanea - Volatile Totem');
