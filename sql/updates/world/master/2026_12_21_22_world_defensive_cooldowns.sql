-- Fortifying Brew 115203 has two dummy effects; its aura 120954 is applied by the script.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_fortifying_brew','spell_monk_fortifying_brew_aura');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(115203,'spell_monk_fortifying_brew'),
(120954,'spell_monk_fortifying_brew_aura');

-- Anti-Magic Zone 51052: its area trigger gives Anti-Magic Zone 145629 (magic damage taken) to every friend inside.
DELETE FROM `areatrigger_template_actions` WHERE `AreaTriggerId`=5070 AND `IsCustom`=0;
INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`,`IsCustom`,`ActionType`,`ActionParam`,`TargetType`) VALUES
(5070,0,1,145629,1);

-- Sentinel 389539 starts at its 15 stacks and loses them one a second after its delay.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_pal_sentinel';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(389539,'spell_pal_sentinel');
