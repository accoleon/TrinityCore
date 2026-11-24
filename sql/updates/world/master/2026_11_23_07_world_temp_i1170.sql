-- TEMP item 1170 (reverted before handing back): DEBUGTEMP1170 scripts + Maisara Caverns Normal world state.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pal_debugtemp1170_cast', 'spell_pal_debugtemp1170_energize');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(19750, 'spell_pal_debugtemp1170_cast'),
(82326, 'spell_pal_debugtemp1170_cast'),
(88852, 'spell_pal_debugtemp1170_energize');
DELETE FROM `world_state` WHERE `ID`=29798;
INSERT INTO `world_state` (`ID`,`DefaultValue`,`MapIDs`,`AreaIDs`,`ScriptName`,`Comment`) VALUES
(29798,1,NULL,NULL,'','TEMP item 1170: Maisara Caverns Normal open for staging');
