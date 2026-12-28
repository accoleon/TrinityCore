-- Brewmaster: Dragonfire Brew's extra breaths on Breath of Fire, Celestial Infusion's share-of-hit absorb
-- Master of Harmony: Aspect of Harmony vitality (Coalescence, Purified Spirit, Way of a Thousand Strikes, Clarity of Purpose),
-- Harmonic Surge and Potential Energy, Balanced Stratagem; Brewmaster: Special Delivery, Anvil and Stave, Elixir of
-- Determination, Gift of the Ox, Strength of Spirit, Chi Burst, Ring of Peace
-- Aspect of Harmony: the monk's damage and healing at hit, triggered spells included
-- Balanced Stratagem: melee abilities and spells at cast
-- Anvil and Stave: a dodge or a miss taken
-- Gift of the Ox: damage taken (every hit counts toward the next Healing Sphere; no chance roll)
-- Ring of Peace: its area trigger knocks entering enemies out
-- Pretense of Instability 393516: every Brew (class mask word 1 0x200000) at its hit on the monk. The client proc flags are the taken ones, which the
-- cast phase of the base row never raises, and the base row's mask leaves out Fortifying Brew and Black Ox Brew.

DELETE FROM `areatrigger_create_properties` WHERE `Id`=718;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `TimeToTargetScale`, `ShapeData0`, `ShapeData1`, `ScriptName`, `VerifiedBuild`) VALUES
(718, 0, 3983, 0, 5000, 8, 8, 'at_monk_ring_of_peace', 40120);

DELETE FROM `spell_proc` WHERE `SpellId` IN (124502, 386937, 450508, 450889);
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `Chance`) VALUES
(124502, 664232, 1, 2, 1027, 0, 100),
(386937, 8872, 7, 2, 20, 0, 100),
(450508, 2446356, 3, 2, 0, 2, 100),
(450889, 87056, 7, 1, 0, 0, 100);

DELETE FROM `spell_proc` WHERE `SpellId`=393516;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask1`, `SpellPhaseMask`) VALUES
(393516, 53, 0x200000, 2);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (123986, 124502, 130654, 148135, 196730, 196734, 216519, 322101, 386937, 450508, 450569, 450711, 450889, 451253, 455179, 1262659, 1271011, 1271045);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((115181, 'spell_monk_breath_of_fire_dragonfire_brew'), (116670, 'spell_monk_vivify_harmonic_surge'), (322507, 'spell_monk_celestial_brew_master_of_harmony'), (1241059, 'spell_monk_celestial_brew_master_of_harmony'), (1241059, 'spell_monk_celestial_infusion'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(115181, 'spell_monk_breath_of_fire_dragonfire_brew'),
(116670, 'spell_monk_vivify_harmonic_surge'),
(123986, 'spell_monk_chi_burst'),
(124502, 'spell_monk_gift_of_the_ox'),
(130654, 'spell_monk_chi_burst_heal'),
(148135, 'spell_monk_chi_burst_damage'),
(196730, 'spell_monk_special_delivery'),
(196734, 'spell_monk_special_delivery_toss'),
(216519, 'spell_monk_celestial_fortune'),
(322101, 'spell_monk_expel_harm_brewmaster'),
(322507, 'spell_monk_celestial_brew_master_of_harmony'),
(386937, 'spell_monk_anvil_and_stave'),
(450508, 'spell_monk_aspect_of_harmony'),
(450569, 'spell_monk_flow_of_chi'),
(450711, 'spell_monk_aspect_of_harmony_spender'),
(450889, 'spell_monk_balanced_stratagem'),
(451253, 'spell_monk_mantra_of_purity_absorb'),
(455179, 'spell_monk_elixir_of_determination'),
(1241059, 'spell_monk_celestial_brew_master_of_harmony'),
(1241059, 'spell_monk_celestial_infusion'),
(1262659, 'spell_monk_vital_flame'),
(1271011, 'spell_monk_harmonic_surge_damage'),
(1271045, 'spell_monk_harmonic_surge_heal');
