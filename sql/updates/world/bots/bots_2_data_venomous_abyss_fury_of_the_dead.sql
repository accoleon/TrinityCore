-- The Venomous Abyss raid buff Fury of the Dead (spell 1296934).
-- Strongblood Jak'mo (265781, the raid's entry hall) gives and takes the account quest Fury of the Dead (96794),
-- whose reward spell is the buff. The buff ends when the player leaves the world (AuraInterruptFlags LeaveWorld)
-- and works only inside the raid's areas (SpellCastingRequirements area group 9205), so the spell_area row casts
-- it again on every entry into the raid zone (16915) once the quest is rewarded.
-- Its damage, healing and absorb percent is the realm world state 31740 (the tooltip's WorldStateExpression 52462
-- compares it with the 15 % cap); the script spell_gen_fury_of_the_dead reads it. The value is 6, the buff's percent
-- in the median reset week of the Warcraft Logs raid finder kills the encounter reference uses (1 % in its first
-- week, 1 % more each week).

DELETE FROM `creature_questender` WHERE `id`=265781;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(265781, 96794);

DELETE FROM `creature_queststarter` WHERE `id`=265781;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(265781, 96794);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry`=265781;

DELETE FROM `spell_area` WHERE `spell`=1296934;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `aura_spell`, `racemask`, `gender`) VALUES
(1296934, 16915, 96794, 0, 0, 2);

DELETE FROM `spell_script_names` WHERE `spell_id`=1296934;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1296934, 'spell_gen_fury_of_the_dead');
