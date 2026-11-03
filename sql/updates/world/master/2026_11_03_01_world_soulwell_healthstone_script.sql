-- Roadmap item 869: the Soulwell's use spell (GO 303148 Data0 = 34130) has a single SCRIPT_EFFECT that
-- nothing handles, so a party member using the Soulwell got no Healthstone. Bind it to the Create Healthstone
-- script, which casts 23517 on the caster (the Soulwell's user) -> Healthstone 5512.
DELETE FROM `spell_script_names` WHERE `spell_id` = 34130 AND `ScriptName` = 'spell_warl_create_healthstone';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(34130, 'spell_warl_create_healthstone');
