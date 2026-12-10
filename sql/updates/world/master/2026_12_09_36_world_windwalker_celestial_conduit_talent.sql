-- Windwalker Celestial Conduit talent 1248989: its override 1248992 (Invoke Xuen 123904 -> Celestial Conduit 443028) follows Invoke
-- Xuen's cast only.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_monk_celestial_conduit_talent';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1248989,'spell_monk_celestial_conduit_talent');
