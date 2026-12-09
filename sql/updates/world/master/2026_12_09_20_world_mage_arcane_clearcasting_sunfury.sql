-- Arcane Mage Clearcasting sources and Sunfury hero talents (spell_mage.cpp):
-- Meteorite 449569 rolls Pyrocosm 1260673's Clearcasting chance when it lands; Spellfire Spheres 448601 conjures
-- Spellfire Sphere 448604; Arcane Phoenix 448659 (Invocation: Arcane Phoenix 448658) casts the phoenix's spells for the
-- Arcane Surge buff's duration and grants Arcane Soul 451038 with Memory of Al'ar 449619 when it expires; Prismatic Bolt's
-- splash 1295939 leaves out the target the bolt hit.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_mage_meteorite_pyrocosm', 'spell_mage_spellfire_spheres', 'spell_mage_arcane_phoenix', 'spell_mage_prismatic_bolt_splash');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(449569, 'spell_mage_meteorite_pyrocosm'),
(448601, 'spell_mage_spellfire_spheres'),
(448659, 'spell_mage_arcane_phoenix'),
(1295939, 'spell_mage_prismatic_bolt_splash');
