-- Frost Death Knight: Frozen Dominion's Mastery from each enemy the Pillar of Frost Remorseless Winter damages, which also releases
-- Cryogenic Chamber
-- Guardian Druid (Elune's Chosen): Atmospheric Exposure from Lunar Beam and Fury of Elune damage; The Light of Elune
-- calls Fury of Elune from Moonfire damage. Both proc from triggered damage (Lunar Beam's area trigger, Moonfire 164812).
-- Guardian Druid: Bear Form applies Fury of Nature's Arcane damage buff and Lycara's Teachings' Versatility
-- Guardian Druid (Druid of the Claw): Wild Guardian awakens a guardian spirit from Rage spending; the spirit's Spirit's Wrath
-- follows Thrash and Mangle while Answered Calling lasts

DELETE FROM `spell_proc` WHERE `SpellId` IN (428655, 429532);
INSERT INTO `spell_proc` (`SpellId`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`) VALUES
(428655, 1, 2, 2),
(429532, 1, 2, 2);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (428655, 429532, 1233152, 1269614);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((5487, 'spell_dru_bear_form_talent_buffs'), (33917, 'spell_dru_wild_guardian_spirit_attack'), (77758, 'spell_dru_wild_guardian_spirit_attack'), (196771, 'spell_dk_remorseless_winter_frozen_dominion'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(5487, 'spell_dru_bear_form_talent_buffs'),
(33917, 'spell_dru_wild_guardian_spirit_attack'),
(77758, 'spell_dru_wild_guardian_spirit_attack'),
(196771, 'spell_dk_remorseless_winter_frozen_dominion'),
(428655, 'spell_dru_the_light_of_elune'),
(429532, 'spell_dru_atmospheric_exposure'),
(1233152, 'spell_dk_remorseless_winter_biting_cold'),
(1233152, 'spell_dk_frozen_dominion_winter'),
(1233152, 'spell_dk_remorseless_winter_cryogenic_chamber'),
(1269614, 'spell_dru_wild_guardian');
