-- One Bad Apple (65595): the Rotting Root 376952's Pulling Root 373356 credits Vine pulled (190052) once its user walks
-- away from the root, and the vine snap 373365 throws its puller away from the root.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (373356,373365);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(373356,'spell_azure_span_pulling_root'),
(373365,'spell_azure_span_pulling_root_snap');
