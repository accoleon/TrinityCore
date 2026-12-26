-- Demonology Diabolist: the rituals grant their Demonic Art when they run out, Ruination and Infernal Bolt spend their buffs,
-- the Overlord's Wicked Cleave, the Mother of Chaos's Chaos Salvo and the Pit Lord's Felseeker strike, and the Overlord and Mother of Chaos attack

UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_warl_overlord' WHERE `entry`=228575;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_warl_mother_of_chaos' WHERE `entry`=228576;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (431944, 432120, 432569, 432596, 432815, 432816, 434404, 434506, 434635);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(431944, 'spell_warl_diabolic_ritual_stage'),
(432120, 'spell_warl_wicked_cleave'),
(432569, 'spell_warl_chaos_salvo'),
(432596, 'spell_warl_diabolist_demon_damage'),
(432815, 'spell_warl_diabolic_ritual_stage'),
(432816, 'spell_warl_diabolic_ritual_stage'),
(434404, 'spell_warl_diabolist_demon_damage'),
(434506, 'spell_warl_infernal_bolt'),
(434635, 'spell_warl_ruination');

-- Infernal Bolt 433891 (the buff) has one charge for any harmful spell of the warlock in the client data: without this row the impact of the
-- Hand of Gul'dan that granted it took it away 0.7 s later. Only Infernal Bolt 434506 (SpellClassOptions: family 5, SpellClassMask4 0x400000) spends it.
DELETE FROM `spell_proc` WHERE `SpellId`=433891;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask3`, `SpellTypeMask`, `SpellPhaseMask`) VALUES
(433891, 5, 4194304, 7, 1);
