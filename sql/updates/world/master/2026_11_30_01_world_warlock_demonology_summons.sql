-- Demonology summons: Hand of Gul'dan, its impact damage, Call Dreadstalkers
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warl_hand_of_guldan','spell_warl_hand_of_guldan_damage','spell_warl_call_dreadstalkers');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(105174,'spell_warl_hand_of_guldan'),
(86040,'spell_warl_hand_of_guldan_damage'),
(104316,'spell_warl_call_dreadstalkers');

-- Wild Imp, Dreadstalker: fight the warlock's target
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_warl_wild_imp' WHERE `entry`=55659;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_warl_dreadstalker' WHERE `entry`=98035;
