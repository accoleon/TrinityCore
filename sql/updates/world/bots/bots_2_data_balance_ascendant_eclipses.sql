-- Balance: Ascendant Eclipses 1261564: an Eclipse grants Ascendant Stars 1263382 for its first three Starsurges or Starfalls,
-- and the instant Wrath or Starfire Ascendant Fires 1263363 gave spends it.
-- Starlord 202345: Starsurge and Starfall add a stack of its haste buff 279709.
-- Balance of All Things 394048: its crit buffs 394049 (Solar) / 394050 (Lunar) start at the maximum stacks on entering
-- an Eclipse and lose one each second.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (394049, 394050);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((48517, 'spell_dru_ascendant_stars_grant'), (48518, 'spell_dru_ascendant_stars_grant'), (78674, 'spell_dru_ascendant_stars_spend'), (78674, 'spell_dru_starlord'), (190984, 'spell_dru_ascendant_fires_spend'), (191034, 'spell_dru_ascendant_stars_spend'), (191034, 'spell_dru_starlord'), (194153, 'spell_dru_ascendant_fires_spend'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(48517, 'spell_dru_ascendant_stars_grant'),
(48518, 'spell_dru_ascendant_stars_grant'),
(78674, 'spell_dru_ascendant_stars_spend'),
(78674, 'spell_dru_starlord'),
(190984, 'spell_dru_ascendant_fires_spend'),
(191034, 'spell_dru_ascendant_stars_spend'),
(191034, 'spell_dru_starlord'),
(194153, 'spell_dru_ascendant_fires_spend'),
(394049, 'spell_dru_balance_of_all_things'),
(394050, 'spell_dru_balance_of_all_things');
