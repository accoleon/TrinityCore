-- Deeply Rooted Elements 378270: AttributesMask 0x2 PROC_ATTR_TRIGGERED_CAN_PROC, so Primal Tide Core's Riptide rolls for
-- Ascendance; spell_sha_deeply_rooted_elements keeps Lava Burst and Stormstrike to the shaman's own casts.
UPDATE `spell_proc` SET `AttributesMask` = `AttributesMask` | 2 WHERE `SpellId` = 378270;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_sha_healing_wave', 'spell_sha_healing_tide_totem', 'spell_sha_healing_tide_totem_heal', 'spell_sha_totem_group_heal',
'spell_sha_poison_cleansing_totem', 'spell_sha_tidecallers_guard', 'spell_sha_earthliving_heal');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(77472, 'spell_sha_healing_wave'),
(108280, 'spell_sha_healing_tide_totem'),
(114942, 'spell_sha_totem_group_heal'),
(458357, 'spell_sha_totem_group_heal'),
(403922, 'spell_sha_poison_cleansing_totem'),
(457481, 'spell_sha_tidecallers_guard'),
(382024, 'spell_sha_earthliving_heal');

-- Poison Cleansing Totem 5923 carries its periodic aura 383014 (a pulse of 403922 every 1.5 s).
DELETE FROM `creature_template_spell` WHERE `CreatureID` = 5923 AND `Index` = 0;
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`, `VerifiedBuild`) VALUES
(5923, 0, 383014, 0);
