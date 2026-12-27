-- Shadow Priest talents and passives: Shadeburst and Haunting Shadows (apparition damage), Ancient Madness, Focused Outburst (Shadow Word:
-- Madness and Void Volley's damage), Mental Fortitude, Maddening Touch, Focused Will, Dispersion's heal, Word of Supremacy, and the
-- Void Tendril and Void Lasher of Idol of C'Thun.
-- Mental Fortitude (377065): Vampiric Touch and Shadow Word: Madness damage. Maddening Touch (391228): Vampiric Touch ticks.
-- Focused Will (45243): melee attacks taken.

UPDATE `creature_template` SET `ScriptName`='npc_pet_pri_void_tendril' WHERE `entry`=192337;
UPDATE `creature_template` SET `ScriptName`='npc_pet_pri_void_lasher' WHERE `entry`=198757;

DELETE FROM `spell_proc` WHERE `SpellId` IN (45243, 377065, 391228);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`) VALUES
(45243, 0, 0, 0, 0, 40, 1, 2, 100),
(377065, 6, 0, 1024, 8388608, 327680, 1, 2, 100),
(391228, 6, 0, 1024, 0, 262144, 1, 2, 100);

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pri_word_of_supremacy', 'spell_pri_focused_will', 'spell_pri_dispersion', 'spell_pri_idol_of_cthun_channel',
'spell_pri_shadow_word_madness_voidform', 'spell_pri_mental_fortitude', 'spell_pri_maddening_touch', 'spell_pri_void_lasher_mind_sear', 'spell_pri_haunting_shadows',
'spell_pri_shadeburst', 'spell_pri_void_volley_damage', 'spell_pri_ancient_madness_lingering');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(21562, 'spell_pri_word_of_supremacy'),
(45243, 'spell_pri_focused_will'),
(47585, 'spell_pri_dispersion'),
(193473, 'spell_pri_idol_of_cthun_channel'),
(335467, 'spell_pri_shadow_word_madness_voidform'),
(377065, 'spell_pri_mental_fortitude'),
(391228, 'spell_pri_maddening_touch'),
(394976, 'spell_pri_idol_of_cthun_channel'),
(394979, 'spell_pri_void_lasher_mind_sear'),
(413231, 'spell_pri_haunting_shadows'),
(1231479, 'spell_pri_shadeburst'),
(1242189, 'spell_pri_void_volley_damage'),
(1264176, 'spell_pri_haunting_shadows'),
(1304485, 'spell_pri_ancient_madness_lingering');
