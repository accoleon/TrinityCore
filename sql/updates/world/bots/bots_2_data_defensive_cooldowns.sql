-- Fortifying Brew 115203 has two dummy effects; its aura 120954 is applied by the script.
-- Anti-Magic Zone 51052: its area trigger gives Anti-Magic Zone 145629 (magic damage taken) to every friend inside.
-- Sentinel 389539 starts at its 15 stacks and loses them one a second after its delay.

DELETE FROM `areatrigger_template_actions` WHERE `AreaTriggerId`=5070;
INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`, `IsCustom`, `ActionType`, `ActionParam`, `TargetType`) VALUES
(5070, 0, 1, 145629, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (120954, 389539);
DELETE FROM `spell_script_names` WHERE `spell_id`=115203 AND `ScriptName`='spell_monk_fortifying_brew';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(115203, 'spell_monk_fortifying_brew'),
(120954, 'spell_monk_fortifying_brew_aura'),
(389539, 'spell_pal_sentinel');
