-- TEMP item 1171 (reverted before handing back): DEBUGTEMP1171 scripts + Maisara Caverns Normal world state.
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_pal_debugtemp1171_cast';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1241413, 'spell_pal_debugtemp1171_cast'),
(24275, 'spell_pal_debugtemp1171_cast'),
(275773, 'spell_pal_debugtemp1171_cast'),
(387812, 'spell_pal_debugtemp1171_cast');
DELETE FROM `world_state` WHERE `ID`=29798;
INSERT INTO `world_state` (`ID`,`DefaultValue`,`MapIDs`,`AreaIDs`,`ScriptName`,`Comment`) VALUES
(29798,1,NULL,NULL,'','TEMP item 1171: Maisara Caverns Normal open for staging');
