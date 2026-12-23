-- The Blood is Life 434260: the Blood Beast 217228 attacks with Corrupted Blood 434574 and stores damage for Blood Eruption 434246.
-- Raise Abomination 1242608: the Abomination 149555 emits Disease Cloud 1244347.
-- Both summons' spells take the owner's attack power; Pact of the San'layn 434261 stores a share of the owner's Shadow damage.
-- Shadow school (32); melee ability, harmful spell and harmful periodic hits (0x10 | 0x10000 | 0x40000); damage, hit phase.
-- Lesser Ghoul summons: Army of the Dead orders in place of a 275430 ghoul, Ruptured Viscera as a ghoul expires.

UPDATE `creature_template` SET `ScriptName`='npc_dk_abomination' WHERE `entry`=149555;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_dk_blood_beast' WHERE `entry`=217228;

DELETE FROM `spell_proc` WHERE `SpellId`=434261;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`) VALUES
(434261, 32, 327696, 1, 2, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (275430, 434261, 434574, 1244347, 1294026);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(275430, 'spell_dk_lesser_ghoul_summon'),
(434261, 'spell_dk_pact_of_the_sanlayn'),
(434574, 'spell_dk_summon_owner_attack_power'),
(1244347, 'spell_dk_summon_owner_attack_power'),
(1294026, 'spell_dk_lesser_ghoul_summon');
