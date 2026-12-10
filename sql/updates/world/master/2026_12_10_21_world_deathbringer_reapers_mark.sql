-- 434765 Reaper's Mark: the marking death knight's Shadow and Frost hits stack it, it explodes (436304) per stack
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_reapers_mark_aura', 'spell_dk_reapers_mark_explosion');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(434765, 'spell_dk_reapers_mark_aura'),
(436304, 'spell_dk_reapers_mark_explosion');
