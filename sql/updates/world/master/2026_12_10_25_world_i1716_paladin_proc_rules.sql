-- Paladin procs whose DB2 proc has no class mask and procs on every melee ability or every cast: each gets a script that
-- limits it to the spells its tooltip names (spell_paladin.cpp spell_pal_proc_from_spells, spell_pal_rush_of_light,
-- spell_pal_will_of_the_dawn). Templar Slash 406647 ends the Templar Strikes override 406648 (spell_pal_templar_slash).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (406646, 406157, 1263920, 431460, 407067, 431406, 406647) AND `ScriptName` IN
('spell_pal_templar_strikes_proc', 'spell_pal_judge_jury_and_executioner_proc', 'spell_pal_born_in_sunlight_proc',
 'spell_pal_dawnlight_proc', 'spell_pal_rush_of_light', 'spell_pal_will_of_the_dawn', 'spell_pal_templar_slash');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(406646, 'spell_pal_templar_strikes_proc'),
(406157, 'spell_pal_judge_jury_and_executioner_proc'),
(1263920, 'spell_pal_born_in_sunlight_proc'),
(431460, 'spell_pal_dawnlight_proc'),
(407067, 'spell_pal_rush_of_light'),
(431406, 'spell_pal_will_of_the_dawn'),
(406647, 'spell_pal_templar_slash');

-- Born in Sunlight 1264050 (no duration) lasts as long as the Avenging Wrath or Crusade it came with.
DELETE FROM `spell_linked_spell` WHERE `spell_trigger` IN (-31884, -454351, -231895) AND `spell_effect` = -1264050;
INSERT INTO `spell_linked_spell` (`spell_trigger`, `spell_effect`, `type`, `comment`) VALUES
(-31884, -1264050, 0, 'Avenging Wrath removed: remove Born in Sunlight'),
(-454351, -1264050, 0, 'Avenging Wrath removed: remove Born in Sunlight'),
(-231895, -1264050, 0, 'Crusade removed: remove Born in Sunlight');

-- Infusion of Light 53576: "Your Holy Shocks have a 10% chance" (effect 0 = 10): every Holy Shock hit rolls 10%, not
-- every critical Holy Shock.
UPDATE `spell_proc` SET `HitMask` = 0, `Chance` = 10 WHERE `SpellId` = 53576;
