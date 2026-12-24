-- Midnight item effects of the Den of Nalorakk reference gear that did nothing:
-- 1310082 Call the Swarm (Band of the Swarmcaller), 1310208 Void Eruption (armor), 1298023 Zatha'tek, Breath of
-- Corruption: item-level scaled damage procs (spell_item.cpp).
-- Brewmaster 12.1 class set: 2pc Hot Potato / Fiery Shrapnel, 4pc Scorched and In Flames (area trigger 43497).
-- Feral 12.1 class set 2pc: Halazzi's Fury after Incarnation / Berserk, by the combo points spent during it.
-- 1258209 Powerful / 1258210 Telluric Eversong Diamond meta gems: amounts per unique gem color.
-- 1296605: counts the combo points of every finisher cast (melee ability or harmful spell, cast phase); its script never procs
-- 43497 In Flames (1301417): an 8 yd sphere for the spell's 5 s; at_monk_in_flames casts Aflame 1301418 every second
-- 1258209 Powerful / 1258210 Telluric Eversong Diamond: per unique Midnight gem color socketed

DELETE FROM `areatrigger_create_properties` WHERE `Id`=43497;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(43497, 0, 43497, 0, 8, 8, 'at_monk_in_flames');

DELETE FROM `areatrigger_template` WHERE `Id`=43497;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(43497, 0);

DELETE FROM `spell_proc` WHERE `SpellId`=1296605;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`) VALUES
(1296605, 65552, 7, 1, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (102543, 106951, 1258209, 1258210, 1296605, 1298023, 1301619, 1310082, 1310088, 1310208, 1310209);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((115181, 'spell_monk_brewmaster_12_1_2pc_breath_of_fire'), (121253, 'spell_monk_brewmaster_12_1_2pc_keg_smash'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(102543, 'spell_dru_feral_12_1_2pc_cooldown'),
(106951, 'spell_dru_feral_12_1_2pc_cooldown'),
(115181, 'spell_monk_brewmaster_12_1_2pc_breath_of_fire'),
(121253, 'spell_monk_brewmaster_12_1_2pc_keg_smash'),
(1258209, 'spell_item_eversong_diamond'),
(1258210, 'spell_item_eversong_diamond'),
(1296605, 'spell_dru_feral_12_1_2pc'),
(1298023, 'spell_item_zathatek_breath_of_corruption'),
(1301619, 'spell_monk_fiery_shrapnel'),
(1310082, 'spell_item_call_the_swarm'),
(1310208, 'spell_item_void_eruption');
