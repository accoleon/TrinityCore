-- Devourer soul economy and in-form damage.
-- Shattered Souls (1227619) shatters souls from triggered damage too (Void Ray ticks, Reap/Cull/Eradicate strikes, Collapsing
-- Star): PROC_ATTR_TRIGGERED_CAN_PROC; the rest of the entry is the spell data's (ProcFlags, Chance) on the hit phase.
DELETE FROM `spell_proc` WHERE `SpellId`=1227619;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(1227619,0,0,0,0,0,0,0,0,7,2,0,2,0,0,0,0,0);
-- Void Ray's form tick (1214595) takes Focused Ray like the base tick; Emptiness (1242504) haste per stack; Soulshaper on the
-- Reap, Cull and Eradicate strikes; Mastery: Monster Within (1238855) reads the Mastery value.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dh_emptiness','spell_dh_soulshaper','spell_dh_mastery_monster_within') OR (`spell_id`=1214595 AND `ScriptName`='spell_dh_focused_ray');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1238855,'spell_dh_mastery_monster_within'),
(1214595,'spell_dh_focused_ray'),
(1242504,'spell_dh_emptiness'),
(1225823,'spell_dh_soulshaper'),
(1245455,'spell_dh_soulshaper'),
(1225827,'spell_dh_soulshaper'),
(1279200,'spell_dh_soulshaper');
