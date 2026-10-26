-- Blessed Hammer 204301: eff1 budget = 30% AP, spent on the enemy's next damage to the paladin (Unit::CalcAbsorbResist)
DELETE FROM `spell_script_names` WHERE `spell_id`=204301 AND `ScriptName`='spell_pal_blessed_hammer';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(204301,'spell_pal_blessed_hammer');
