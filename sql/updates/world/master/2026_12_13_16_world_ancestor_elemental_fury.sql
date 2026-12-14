-- The Ancestor's Lava Burst carries Elemental Fury's critical strike damage in spell_sha_ancestor_lava_burst; no
-- separate script binds to the Ancestor's spells.
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_sha_ancestor_elemental_fury';
