-- Hunter's Ritual Stone (1295897, linked by the equip aura 1297382) and Rune of Lynxlike Reflexes (1279605): their buffs have base
-- points 0 and take their rating from the script. Proc flags, procs per minute and cooldown are the DB2 values.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_item_hunters_ritual_stone', 'spell_omnium_folio_lynxlike_reflexes');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1295897, 'spell_item_hunters_ritual_stone'),
(1279605, 'spell_omnium_folio_lynxlike_reflexes');
