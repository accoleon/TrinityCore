-- Sudden Death 52437 spent: Imminent Demise and Unrelenting Onslaught; Summon Darkglare's area dummy reaches only afflicted enemies

DELETE FROM `spell_script_names` WHERE `spell_id`=52437;
DELETE FROM `spell_script_names` WHERE `spell_id`=205180 AND `ScriptName`='spell_warl_summon_darkglare_afflicted';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(52437, 'spell_warr_sudden_death_spent'),
(205180, 'spell_warl_summon_darkglare_afflicted');
