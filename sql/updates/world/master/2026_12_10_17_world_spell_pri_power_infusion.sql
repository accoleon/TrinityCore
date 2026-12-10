-- 10060 Power Infusion: Twins of the Sun Priestess 373466 also grants the priest its effect
DELETE FROM `spell_script_names` WHERE `spell_id` = 10060 AND `ScriptName` = 'spell_pri_power_infusion';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(10060, 'spell_pri_power_infusion');
