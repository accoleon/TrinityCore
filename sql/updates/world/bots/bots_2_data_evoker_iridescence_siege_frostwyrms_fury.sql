-- Devastation: Iridescence's color buffs feed the next spells of their color (Disintegrate and Azure Strike blue, Living
-- Flame and Pyre red); Unrelenting Siege's buff stacks each second in combat. Frost: Frostwyrm's Fury strikes the enemies
-- in front of the Death Knight, and Chosen of Frostbrood's recalled one (1265384) at its own effectiveness.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (279302, 279303, 441248, 1265384);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((356995, 'spell_evo_iridescence_disintegrate'), (357212, 'spell_evo_iridescence_red'), (361500, 'spell_evo_iridescence_red'), (362969, 'spell_evo_iridescence_blue'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(279302, 'spell_dk_frostwyrms_fury'),
(279303, 'spell_dk_frostwyrms_fury_damage'),
(356995, 'spell_evo_iridescence_disintegrate'),
(357212, 'spell_evo_iridescence_red'),
(361500, 'spell_evo_iridescence_red'),
(362969, 'spell_evo_iridescence_blue'),
(441248, 'spell_evo_unrelenting_siege'),
(1265384, 'spell_dk_frostwyrms_fury');
