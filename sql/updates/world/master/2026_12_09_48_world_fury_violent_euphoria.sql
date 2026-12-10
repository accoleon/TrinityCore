-- Violent Euphoria 1270717: Bladestorm's end grants 15% haste (1270731) for 8 sec.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_warr_bladestorm_violent_euphoria';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(227847, 'spell_warr_bladestorm_violent_euphoria'),
(446035, 'spell_warr_bladestorm_violent_euphoria');
