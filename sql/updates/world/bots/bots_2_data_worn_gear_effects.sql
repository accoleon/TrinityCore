-- Hunter's Ritual Stone (1295897, linked by the equip aura 1297382) and Rune of Lynxlike Reflexes (1279605) and
-- Hunt (1252457, linked by the equip auras 1245054 and 1245050) and Adorned Fang (1296881, linked by the equip aura
-- 1296870; its proc effect names no spell in DB2): their buffs have base
-- points 0 and take their rating from the script. Proc flags, procs per minute and cooldown are the DB2 values.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1252457, 1279605, 1295897, 1296881);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1252457, 'spell_item_darkmoon_hunt'),
(1279605, 'spell_omnium_folio_lynxlike_reflexes'),
(1295897, 'spell_item_hunters_ritual_stone'),
(1296881, 'spell_item_adorned_fang');
