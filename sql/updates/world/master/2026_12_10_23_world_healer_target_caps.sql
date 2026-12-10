-- 85222 Light of Dawn: up to 5 injured allies (effect 1); 1253593 Void Shield: 3 allies (effect 1)
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pal_light_of_dawn', 'spell_pri_void_shield');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(85222, 'spell_pal_light_of_dawn'),
(1253593, 'spell_pri_void_shield');

-- 1253590 Master the Darkness: procs from Penance (family flags 1 0x800000) and Mind Blast (family flags 0 0x2000)
UPDATE `spell_proc` SET `SpellFamilyMask0` = 0x00002000, `SpellFamilyMask1` = 0x00800000 WHERE `SpellId` = 1253590;
