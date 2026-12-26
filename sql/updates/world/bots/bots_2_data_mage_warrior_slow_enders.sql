-- Spells that end the slows on their caster through a talent.
-- Energized Barriers 386828: Ice Barrier 11426, Blazing Barrier 235313, Prismatic Barrier 235450 (spell_mage.cpp).
-- Fearless 1271925: Berserker Rage 18499 (spell_warrior.cpp).

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_mage_energized_barriers', 'spell_warr_berserker_rage_fearless');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(11426, 'spell_mage_energized_barriers'),
(235313, 'spell_mage_energized_barriers'),
(235450, 'spell_mage_energized_barriers'),
(18499, 'spell_warr_berserker_rage_fearless');
