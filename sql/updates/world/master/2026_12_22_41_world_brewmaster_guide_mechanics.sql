-- Spinning Crane Kick (damage) 107270: each spin that deals damage grants a Brewmaster Shuffle for 322700's second
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_monk_spinning_crane_kick_shuffle';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(107270, 'spell_monk_spinning_crane_kick_shuffle');

-- Healing Sphere: the area trigger 373 of 124503 (right of the monk) and 124506 (front left), which Gift of the Ox and Spirit of
-- the Ox leave for the monk to take; the script checks the monk's distance itself
DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=0 AND `Id`=373;
INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`MoveCurveId`,`ScaleCurveId`,`MorphCurveId`,`FacingCurveId`,`AnimId`,`AnimKitId`,`DecalPropertiesId`,`SpellForVisuals`,`TimeToTargetScale`,`Shape`,`ShapeData0`,`ShapeData1`,`ShapeData2`,`ShapeData3`,`ShapeData4`,`ShapeData5`,`ShapeData6`,`ShapeData7`,`ScriptName`,`VerifiedBuild`) VALUES
(373,0,3282,0,0,0,0,0,0,-1,0,0,NULL,0,0,1,1,0,0,0,0,0,0,'at_monk_healing_sphere',0);

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_gift_of_the_ox_heal', 'spell_monk_expel_harm_damage');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(124507, 'spell_monk_gift_of_the_ox_heal'),
(115129, 'spell_monk_expel_harm_damage');

-- Exploding Keg readies Keg Smash; Empty the Cellar's channel throws its kegs
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_exploding_keg', 'spell_monk_empty_the_cellar');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(325153, 'spell_monk_exploding_keg'),
(1263438, 'spell_monk_empty_the_cellar');

-- Flurry Strikes, Shado Over the Battlefield, Stand Ready and Wisdom of the Wall of a Shado-Pan Brewmaster. The two auras hold
-- dummy effects only, so they need a proc row: a weapon swing that hits, and any attack of the monk.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_breath_of_fire_wisdom_of_the_wall', 'spell_monk_flurry_strike', 'spell_monk_flurry_strikes', 'spell_monk_stand_ready');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(115181, 'spell_monk_breath_of_fire_wisdom_of_the_wall'),
(450617, 'spell_monk_flurry_strike'),
(451250, 'spell_monk_flurry_strike'),
(450615, 'spell_monk_flurry_strikes'),
(1237196, 'spell_monk_stand_ready');

DELETE FROM `spell_proc` WHERE `SpellId` IN (450615, 1237196);
INSERT INTO `spell_proc` (`SpellId`,`ProcFlags`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`Chance`) VALUES
(450615, 0x4, 1, 2, 0x3, 100),
(1237196, 0x11014, 1, 2, 0x3, 100);

-- Staggering Strikes, Awakening Spirit and Niuzao's Resolve
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_staggering_strikes', 'spell_monk_awakening_spirit', 'spell_monk_awakening_spirit_absorb', 'spell_monk_niuzaos_resolve');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(387625, 'spell_monk_staggering_strikes'),
(1262628, 'spell_monk_awakening_spirit'),
(1263631, 'spell_monk_awakening_spirit_absorb'),
(1241109, 'spell_monk_niuzaos_resolve');

-- Charred Passions and Celestial Flames
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_charred_passions', 'spell_monk_charred_passions_hit', 'spell_monk_celestial_flames', 'spell_monk_celestial_flames_splash');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(386965, 'spell_monk_charred_passions'),
(205523, 'spell_monk_charred_passions_hit'),
(107270, 'spell_monk_charred_passions_hit'),
(1263353, 'spell_monk_celestial_flames'),
(196733, 'spell_monk_celestial_flames_splash');

-- Chi Wave: ready every 15 s, released by Keg Smash, Rising Sun Kick, Vivify or Sheilun's Gift
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_chi_wave', 'spell_monk_chi_wave_ready');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(450391, 'spell_monk_chi_wave'),
(450380, 'spell_monk_chi_wave_ready');

