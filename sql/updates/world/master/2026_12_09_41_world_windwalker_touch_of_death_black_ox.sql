-- Windwalker: Whirling Dragon Punch's enabler also follows Rushing Wind Kick 467307 (it shares Rising Sun Kick's charge category 1518);
-- Improved Touch of Death 322113 keeps Touch of Death Notification 1221044 on an eligible target, Touch of Death 322109 damage;
-- Strength of the Black Ox stomp 443127 reduced beyond its target cap; Invoke Xuen 123904 drives Xuen's Crackling Tiger Lightning 123996 (the monk's attack power);
-- Whirling Dragon Punch 152175 strikes (451767 on the target, 158221 around the monk).
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
    (467307, 'spell_monk_whirling_dragon_punch_enabler'),
    (322113, 'spell_monk_improved_touch_of_death'),
    (322109, 'spell_monk_touch_of_death'),
    (443127, 'spell_monk_strength_of_the_black_ox_stomp'),
    (123904, 'spell_monk_invoke_xuen'),
    (123996, 'spell_monk_crackling_tiger_lightning'),
    (152175, 'spell_monk_whirling_dragon_punch'),
    (158221, 'spell_monk_whirling_dragon_punch_area'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(467307, 'spell_monk_whirling_dragon_punch_enabler'),
(322113, 'spell_monk_improved_touch_of_death'),
(322109, 'spell_monk_touch_of_death'),
(443127, 'spell_monk_strength_of_the_black_ox_stomp'),
(123904, 'spell_monk_invoke_xuen'),
(123996, 'spell_monk_crackling_tiger_lightning'),
(152175, 'spell_monk_whirling_dragon_punch'),
(158221, 'spell_monk_whirling_dragon_punch_area');
