-- Elemental Fury raises the critical strike damage of the Ancestor's Lava Burst, Chain Lightning and Elemental Blast.
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_sha_ancestor_elemental_fury';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(447419, 'spell_sha_ancestor_elemental_fury'),
(447425, 'spell_sha_ancestor_elemental_fury'),
(465717, 'spell_sha_ancestor_elemental_fury');
