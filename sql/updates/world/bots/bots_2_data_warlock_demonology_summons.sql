-- Demonology summons: Hand of Gul'dan, its impact damage, Call Dreadstalkers
-- Wild Imp, Dreadstalker: fight the warlock's target

UPDATE `creature_template` SET `ScriptName`='npc_warl_wild_imp' WHERE `entry`=55659;
UPDATE `creature_template` SET `ScriptName`='npc_warl_dreadstalker' WHERE `entry`=98035;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (86040, 104316, 105174);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(86040, 'spell_warl_hand_of_guldan_damage'),
(104316, 'spell_warl_call_dreadstalkers'),
(105174, 'spell_warl_hand_of_guldan');
