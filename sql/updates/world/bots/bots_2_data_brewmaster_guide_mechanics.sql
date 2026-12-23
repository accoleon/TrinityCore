-- Spinning Crane Kick (damage) 107270: each spin that deals damage grants a Brewmaster Shuffle for 322700's second
-- Healing Sphere: the area trigger 373 of 124503 (right of the monk) and 124506 (front left), which Gift of the Ox and Spirit of
-- the Ox leave for the monk to take; the script checks the monk's distance itself
-- Exploding Keg readies Keg Smash; Empty the Cellar's channel throws its kegs
-- Flurry Strikes, Shado Over the Battlefield, Stand Ready and Wisdom of the Wall of a Shado-Pan Brewmaster. The two auras hold
-- dummy effects only, so they need a proc row: a weapon swing that hits, and any attack of the monk.
-- Staggering Strikes, Awakening Spirit and Niuzao's Resolve
-- Charred Passions and Celestial Flames
-- Chi Wave: ready every 15 s, released by Keg Smash, Rising Sun Kick, Vivify or Sheilun's Gift

DELETE FROM `areatrigger_create_properties` WHERE `Id`=373;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(373, 0, 3282, 0, 1, 1, 'at_monk_healing_sphere');

DELETE FROM `spell_proc` WHERE `SpellId` IN (450615, 1237196);
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `Chance`) VALUES
(450615, 4, 1, 2, 3, 100),
(1237196, 69652, 1, 2, 3, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (115129, 124507, 196733, 325153, 386965, 387625, 450380, 450391, 450615, 450617, 451250, 1237196, 1241109, 1262628, 1263353, 1263438, 1263631);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((107270, 'spell_monk_charred_passions_hit'), (107270, 'spell_monk_spinning_crane_kick_shuffle'), (115181, 'spell_monk_breath_of_fire_wisdom_of_the_wall'), (205523, 'spell_monk_charred_passions_hit'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(107270, 'spell_monk_charred_passions_hit'),
(107270, 'spell_monk_spinning_crane_kick_shuffle'),
(115129, 'spell_monk_expel_harm_damage'),
(115181, 'spell_monk_breath_of_fire_wisdom_of_the_wall'),
(124507, 'spell_monk_gift_of_the_ox_heal'),
(196733, 'spell_monk_celestial_flames_splash'),
(205523, 'spell_monk_charred_passions_hit'),
(325153, 'spell_monk_exploding_keg'),
(386965, 'spell_monk_charred_passions'),
(387625, 'spell_monk_staggering_strikes'),
(450380, 'spell_monk_chi_wave_ready'),
(450391, 'spell_monk_chi_wave'),
(450615, 'spell_monk_flurry_strikes'),
(450617, 'spell_monk_flurry_strike'),
(451250, 'spell_monk_flurry_strike'),
(1237196, 'spell_monk_stand_ready'),
(1241109, 'spell_monk_niuzaos_resolve'),
(1262628, 'spell_monk_awakening_spirit'),
(1263353, 'spell_monk_celestial_flames'),
(1263438, 'spell_monk_empty_the_cellar'),
(1263631, 'spell_monk_awakening_spirit_absorb');
