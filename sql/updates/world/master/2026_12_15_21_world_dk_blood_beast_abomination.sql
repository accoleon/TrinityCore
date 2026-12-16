-- The Blood is Life 434260: the Blood Beast 217228 attacks with Corrupted Blood 434574 and stores damage for Blood Eruption 434246.
-- Raise Abomination 1242608: the Abomination 149555 emits Disease Cloud 1244347.
-- Both summons' spells take the owner's attack power; Pact of the San'layn 434261 stores a share of the owner's Shadow damage.
UPDATE `creature_template` SET `ScriptName`='npc_dk_blood_beast', `AIName`='' WHERE `entry`=217228;
UPDATE `creature_template` SET `ScriptName`='npc_dk_abomination', `AIName`='' WHERE `entry`=149555;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (434574,1244347) AND `ScriptName`='spell_dk_summon_owner_attack_power';
DELETE FROM `spell_script_names` WHERE `spell_id`=434261 AND `ScriptName`='spell_dk_pact_of_the_sanlayn';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(434574,'spell_dk_summon_owner_attack_power'),
(1244347,'spell_dk_summon_owner_attack_power'),
(434261,'spell_dk_pact_of_the_sanlayn');

-- Shadow school (32); melee ability, harmful spell and harmful periodic hits (0x10 | 0x10000 | 0x40000); damage, hit phase.
DELETE FROM `spell_proc` WHERE `SpellId`=434261;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(434261,32,0,0,0,0,0,0x50010,0,1,2,0,0,0,0,100,0,0);

-- Lesser Ghoul summons: Army of the Dead orders in place of a 275430 ghoul, Ruptured Viscera as a ghoul expires.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (275430,1294026) AND `ScriptName`='spell_dk_lesser_ghoul_summon';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(275430,'spell_dk_lesser_ghoul_summon'),
(1294026,'spell_dk_lesser_ghoul_summon');
