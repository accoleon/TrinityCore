-- Frost Death Knight: Frozen Dominion's Mastery from each enemy the Pillar of Frost Remorseless Winter damages
DELETE FROM `spell_script_names` WHERE `spell_id`=1233152 AND `ScriptName`='spell_dk_frozen_dominion_winter';
DELETE FROM `spell_script_names` WHERE `spell_id`=196771 AND `ScriptName`='spell_dk_remorseless_winter_frozen_dominion';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1233152,'spell_dk_frozen_dominion_winter'),
(196771,'spell_dk_remorseless_winter_frozen_dominion');

-- Guardian Druid (Elune's Chosen): Atmospheric Exposure from Lunar Beam and Fury of Elune damage; The Light of Elune
-- calls Fury of Elune from Moonfire damage. Both proc from triggered damage (Lunar Beam's area trigger, Moonfire 164812).
DELETE FROM `spell_script_names` WHERE `spell_id`=429532 AND `ScriptName`='spell_dru_atmospheric_exposure';
DELETE FROM `spell_script_names` WHERE `spell_id`=428655 AND `ScriptName`='spell_dru_the_light_of_elune';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(429532,'spell_dru_atmospheric_exposure'),
(428655,'spell_dru_the_light_of_elune');

DELETE FROM `spell_proc` WHERE `SpellId` IN (429532,428655);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(429532,0x0,0,0x00000000,0x00000000,0x00000000,0x00000000,0x0,0x0,0x1,0x2,0x0,0x2,0x0,0,0,0,0),
(428655,0x0,0,0x00000000,0x00000000,0x00000000,0x00000000,0x0,0x0,0x1,0x2,0x0,0x2,0x0,0,0,0,0);

-- Guardian Druid: Bear Form applies Fury of Nature's Arcane damage buff and Lycara's Teachings' Versatility
DELETE FROM `spell_script_names` WHERE `spell_id`=5487 AND `ScriptName`='spell_dru_bear_form_talent_buffs';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(5487,'spell_dru_bear_form_talent_buffs');

-- Guardian Druid (Druid of the Claw): Wild Guardian awakens a guardian spirit from Rage spending; the spirit's Spirit's Wrath
-- follows Thrash and Mangle while Answered Calling lasts
DELETE FROM `spell_script_names` WHERE `spell_id`=1269614 AND `ScriptName`='spell_dru_wild_guardian';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (77758,33917) AND `ScriptName`='spell_dru_wild_guardian_spirit_attack';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1269614,'spell_dru_wild_guardian'),
(77758,'spell_dru_wild_guardian_spirit_attack'),
(33917,'spell_dru_wild_guardian_spirit_attack');
