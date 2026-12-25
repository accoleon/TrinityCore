-- Demonology's other demons: the Imp Lord (Grimoire: Imp Lord 1276452) casts Greater Felbolt, the Gloomhound (Mark of Shatug 455449)
-- fights at its warlock's side, the Pit Lord channels Felseeker, Diabolic Oculi gaze (Looks That Kill 1268713), Blighted Maw 1276956

UPDATE `creature_template` SET `ScriptName`='npc_warl_imp_lord' WHERE `entry`=258584;
UPDATE `creature_template` SET `ScriptName`='npc_warl_gloomhound' WHERE `entry`=226268;
UPDATE `creature_template` SET `ScriptName`='npc_warl_pit_lord' WHERE `entry`=228574;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warl_demonic_oculi', 'spell_warl_blighted_maw');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1269643, 'spell_warl_demonic_oculi'),
(1276960, 'spell_warl_blighted_maw');
