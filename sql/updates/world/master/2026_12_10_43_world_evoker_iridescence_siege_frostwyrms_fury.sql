-- Devastation: Iridescence's color buffs feed the next spells of their color (Disintegrate and Azure Strike blue, Living
-- Flame and Pyre red); Unrelenting Siege's buff stacks each second in combat. Frost: Frostwyrm's Fury strikes the enemies
-- in front of the Death Knight.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_evo_iridescence_blue','spell_evo_iridescence_red','spell_evo_iridescence_disintegrate','spell_evo_unrelenting_siege','spell_dk_frostwyrms_fury');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(362969,'spell_evo_iridescence_blue'),
(361500,'spell_evo_iridescence_red'),
(357212,'spell_evo_iridescence_red'),
(356995,'spell_evo_iridescence_disintegrate'),
(441248,'spell_evo_unrelenting_siege'),
(279302,'spell_dk_frostwyrms_fury');
