-- Brewmaster: Dragonfire Brew's extra breaths on Breath of Fire, Celestial Infusion's share-of-hit absorb
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_breath_of_fire_dragonfire_brew','spell_monk_celestial_infusion');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(115181,'spell_monk_breath_of_fire_dragonfire_brew'),
(1241059,'spell_monk_celestial_infusion');
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_vital_flame','spell_monk_celestial_fortune');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1262659,'spell_monk_vital_flame'),
(216519,'spell_monk_celestial_fortune');
-- Master of Harmony: Aspect of Harmony vitality (Coalescence, Purified Spirit, Way of a Thousand Strikes, Clarity of Purpose),
-- Harmonic Surge and Potential Energy, Balanced Stratagem; Brewmaster: Special Delivery, Anvil and Stave, Elixir of
-- Determination, Gift of the Ox, Strength of Spirit, Chi Burst, Ring of Peace
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_aspect_of_harmony','spell_monk_aspect_of_harmony_spender',
    'spell_monk_celestial_brew_master_of_harmony','spell_monk_vivify_harmonic_surge','spell_monk_harmonic_surge_damage',
    'spell_monk_harmonic_surge_heal','spell_monk_balanced_stratagem','spell_monk_special_delivery','spell_monk_special_delivery_toss',
    'spell_monk_anvil_and_stave','spell_monk_elixir_of_determination','spell_monk_gift_of_the_ox','spell_monk_expel_harm_brewmaster',
    'spell_monk_chi_burst','spell_monk_chi_burst_damage','spell_monk_chi_burst_heal','spell_monk_mantra_of_purity_absorb','spell_monk_flow_of_chi');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(450508,'spell_monk_aspect_of_harmony'),
(450711,'spell_monk_aspect_of_harmony_spender'),
(322507,'spell_monk_celestial_brew_master_of_harmony'),
(1241059,'spell_monk_celestial_brew_master_of_harmony'),
(116670,'spell_monk_vivify_harmonic_surge'),
(1271011,'spell_monk_harmonic_surge_damage'),
(1271045,'spell_monk_harmonic_surge_heal'),
(450889,'spell_monk_balanced_stratagem'),
(196730,'spell_monk_special_delivery'),
(196734,'spell_monk_special_delivery_toss'),
(386937,'spell_monk_anvil_and_stave'),
(455179,'spell_monk_elixir_of_determination'),
(124502,'spell_monk_gift_of_the_ox'),
(322101,'spell_monk_expel_harm_brewmaster'),
(123986,'spell_monk_chi_burst'),
(148135,'spell_monk_chi_burst_damage'),
(130654,'spell_monk_chi_burst_heal'),
(451253,'spell_monk_mantra_of_purity_absorb'),
(450569,'spell_monk_flow_of_chi');

-- Aspect of Harmony: the monk's damage and healing at hit, triggered spells included
-- Balanced Stratagem: melee abilities and spells at cast
-- Anvil and Stave: a dodge or a miss taken
-- Gift of the Ox: damage taken (every hit counts toward the next Healing Sphere; no chance roll)
DELETE FROM `spell_proc` WHERE `SpellId` IN (450508,450889,386937,124502);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(450508,0,0,0,0,0,0,0x255414,0,0x3,0x2,0x0,0x2,0,0,100,0,0),
(450889,0,0,0,0,0,0,0x15410,0,0x7,0x1,0x0,0x0,0,0,100,0,0),
(386937,0,0,0,0,0,0,0x22A8,0,0x7,0x2,0x14,0x0,0,0,100,0,0),
(124502,0,0,0,0,0,0,0xA22A8,0,0x1,0x2,0x403,0x0,0,0,100,0,0);

-- Ring of Peace: its area trigger knocks entering enemies out
UPDATE `areatrigger_create_properties` SET `ScriptName`='at_monk_ring_of_peace' WHERE `Id`=718 AND `IsCustom`=0;
