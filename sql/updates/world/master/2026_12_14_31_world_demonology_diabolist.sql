-- Demonology Diabolist: the rituals grant their Demonic Art when they run out, Ruination and Infernal Bolt spend their buffs,
-- the Overlord's Wicked Cleave and the Mother of Chaos's Chaos Salvo strike, and the Overlord and Mother of Chaos attack
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warl_diabolic_ritual_stage', 'spell_warl_ruination', 'spell_warl_infernal_bolt', 'spell_warl_wicked_cleave', 'spell_warl_chaos_salvo');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(431944, 'spell_warl_diabolic_ritual_stage'),
(432815, 'spell_warl_diabolic_ritual_stage'),
(432816, 'spell_warl_diabolic_ritual_stage'),
(434635, 'spell_warl_ruination'),
(434506, 'spell_warl_infernal_bolt'),
(432120, 'spell_warl_wicked_cleave'),
(432569, 'spell_warl_chaos_salvo');

UPDATE `creature_template` SET `ScriptName` = 'npc_warl_overlord' WHERE `entry` = 228575;
UPDATE `creature_template` SET `ScriptName` = 'npc_warl_mother_of_chaos' WHERE `entry` = 228576;
