-- Death Strike's count of the damage taken: hits that were absorbed whole, and those of triggered spells, too (hit mask normal, critical, absorb).
-- Beacon of the Savior follows the target of a heal, 5 s apart (the client data's recovery).
-- Holy Bulwark's absorb rolls Reflection of Radiance.

DELETE FROM `spell_proc` WHERE `SpellId` IN (89832, 1245368);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `Chance`, `Cooldown`) VALUES
(89832, 0, 0, 0, 1027, 2, 100, 0),
(1245368, 10, 2, 2, 0, 0, 100, 5000);

DELETE FROM `spell_script_names` WHERE `spell_id`=432607;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(432607, 'spell_pal_holy_bulwark_shield');
