-- Restoration Shaman, Farseer: the shaman's heals make each Ancestor cast a similar heal and Unleash Life calls an Ancestor
-- (Call of the Ancestors 443450), Mystic Knowledge 1270450, and Hydrobubble 444490's decay (Final Calling 443446).

DELETE FROM `spell_script_names` WHERE `spell_id` IN (73685, 444490);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((1064, 'spell_sha_ancestors_heal'), (5394, 'spell_sha_ancestors_heal'), (61295, 'spell_sha_ancestors_heal'), (73920, 'spell_sha_ancestors_heal'), (77472, 'spell_sha_ancestors_heal'), (108280, 'spell_sha_ancestors_heal'), (378081, 'spell_sha_mystic_knowledge'), (443454, 'spell_sha_mystic_knowledge'), (1267068, 'spell_sha_ancestors_heal'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1064, 'spell_sha_ancestors_heal'),
(5394, 'spell_sha_ancestors_heal'),
(61295, 'spell_sha_ancestors_heal'),
(73685, 'spell_sha_ancestors_heal'),
(73920, 'spell_sha_ancestors_heal'),
(77472, 'spell_sha_ancestors_heal'),
(108280, 'spell_sha_ancestors_heal'),
(378081, 'spell_sha_mystic_knowledge'),
(443454, 'spell_sha_mystic_knowledge'),
(444490, 'spell_sha_hydrobubble'),
(1267068, 'spell_sha_ancestors_heal');
