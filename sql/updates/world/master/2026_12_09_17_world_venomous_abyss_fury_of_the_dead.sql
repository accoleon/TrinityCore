-- The Venomous Abyss raid buff Fury of the Dead (spell 1296934).
-- Strongblood Jak'mo (265781, the raid's entry hall) gives and takes the account quest Fury of the Dead (96794),
-- whose reward spell is the buff. The buff ends when the player leaves the world (AuraInterruptFlags LeaveWorld)
-- and works only inside the raid's areas (SpellCastingRequirements area group 9205), so the spell_area row casts
-- it again on every entry into the raid zone (16915) once the quest is rewarded.
-- Its damage, healing and absorb percent is the realm world state 31740 (the tooltip's WorldStateExpression 52462
-- compares it with the 15 % cap); the script spell_gen_fury_of_the_dead reads it. The value is 6, the buff's percent
-- in the median reset week of the Warcraft Logs raid finder kills the encounter reference uses (1 % in its first
-- week, 1 % more each week).
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=265781;

DELETE FROM `creature_queststarter` WHERE `id`=265781 AND `quest`=96794;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (265781,96794,0);
DELETE FROM `creature_questender` WHERE `id`=265781 AND `quest`=96794;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (265781,96794,0);

DELETE FROM `spell_area` WHERE `spell`=1296934 AND `area`=16915;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`gender`,`flags`,`quest_start_status`,`quest_end_status`) VALUES
(1296934,16915,96794,0,0,0,2,3,64,11);

DELETE FROM `world_state` WHERE `ID`=31740;
INSERT INTO `world_state` (`ID`,`DefaultValue`,`MapIDs`,`AreaIDs`,`ScriptName`,`Comment`) VALUES
(31740,6,NULL,NULL,'','The Venomous Abyss - Fury of the Dead - damage and healing percent');

DELETE FROM `spell_script_names` WHERE `spell_id`=1296934;
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (1296934,'spell_gen_fury_of_the_dead');
