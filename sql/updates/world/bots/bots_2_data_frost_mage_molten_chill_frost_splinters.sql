-- Frost Mage hero talents.
-- Molten Chill 1262844: SPELL_ATTR3_CAN_PROC_FROM_PROCS with no class mask, so no proc data is generated for it. The
-- row procs it on the damage hit of any harmful spell; spell_mage_molten_chill keeps the Frostfire ones and applies
-- Ignite 1262887.
-- Spellslinger Frost Splinters 443722: spell_mage_splintering_sorcery conjures them on Frostbolt 116, Flurry 44614 and
-- Glacial Spike 199786 casts, spell_mage_splinterstorm_ray_of_frost on Ray of Frost 205021 ticks, and
-- spell_mage_frost_splinter handles Spellfrost Teachings and Infused Splinters on each hit.

DELETE FROM `spell_proc` WHERE `SpellId`=1262844;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Chance`) VALUES
(1262844, 3, 65536, 1, 2, 2, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (443722, 1262844);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((116, 'spell_mage_splintering_sorcery'), (44614, 'spell_mage_splintering_sorcery'), (199786, 'spell_mage_splintering_sorcery'), (205021, 'spell_mage_splinterstorm_ray_of_frost'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(116, 'spell_mage_splintering_sorcery'),
(44614, 'spell_mage_splintering_sorcery'),
(199786, 'spell_mage_splintering_sorcery'),
(205021, 'spell_mage_splinterstorm_ray_of_frost'),
(443722, 'spell_mage_frost_splinter'),
(1262844, 'spell_mage_molten_chill');
