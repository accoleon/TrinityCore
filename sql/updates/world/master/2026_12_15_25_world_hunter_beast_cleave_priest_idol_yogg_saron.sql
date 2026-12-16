-- Beast Cleave: the pet's 118455 cleaves its melee swings and melee abilities (spell_hun_beast_cleave_pet); the cleave
-- spells strike the enemies around the hit target, not the target itself (spell_hun_cleave_others).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (118455,118459,389448,1299409) AND `ScriptName` IN ('spell_hun_beast_cleave_pet','spell_hun_cleave_others');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(118455,'spell_hun_beast_cleave_pet'),
(118459,'spell_hun_cleave_others'),
(389448,'spell_hun_cleave_others'),
(1299409,'spell_hun_cleave_others');

-- 118455 procs on the pet's melee swing (PROC_FLAG_DEAL_MELEE_SWING 0x4) and melee ability hits (0x10), damage only.
DELETE FROM `spell_proc` WHERE `SpellId`=118455;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(118455,0,0,0,0,0,0,0x14,0,0x1,0x2,0,0,0,0,100,0,0);

-- Idol of Yogg-Saron: the Thing from Beyond casts Void Spike at its priest's target.
UPDATE `creature_template` SET `ScriptName`='npc_pet_pri_thing_from_beyond' WHERE `entry`=189988;
