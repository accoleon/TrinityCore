-- Totemic Projection 108287: relocates the shaman's active totems to the target location.
DELETE FROM `spell_script_names` WHERE `spell_id` = 108287 AND `ScriptName` = 'spell_sha_totemic_projection';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (108287, 'spell_sha_totemic_projection');
