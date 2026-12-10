-- 434765 Reaper's Mark: the marking death knight's Shadow and Frost hits stack it, it explodes (436304) per stack
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_reapers_mark_aura', 'spell_dk_reapers_mark_explosion');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(434765, 'spell_dk_reapers_mark_aura'),
(436304, 'spell_dk_reapers_mark_explosion');

-- Exterminate: Reaper's Mark explosion (441378) and the class set (1265855) grant 441416; each Obliterate spends a stack on the two scythes
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_reapers_mark_exterminate', 'spell_dk_obliterate_exterminate', 'spell_dk_exterminate_buff');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(439843, 'spell_dk_reapers_mark_exterminate'),
(49020, 'spell_dk_obliterate_exterminate'),
(441416, 'spell_dk_exterminate_buff');

-- Exterminate scythes: one damage effect per spec (effect 0 Blood, effect 1 the others)
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_dk_deathbringer_spec_damage';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(441424, 'spell_dk_deathbringer_spec_damage'),
(441426, 'spell_dk_deathbringer_spec_damage');
