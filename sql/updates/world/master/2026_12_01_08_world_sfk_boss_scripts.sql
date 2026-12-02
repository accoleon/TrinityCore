-- Shadowfang Keep: the five boss scripts (ported from the Cataclysm Preservation Project, item 1156)

-- Script names; the bosses' and adds' AIName is cleared (the C++ scripts replace SmartAI)
UPDATE `creature_template` SET `ScriptName` = 'boss_baron_ashbury', `AIName` = '' WHERE `entry` = 46962;
UPDATE `creature_template` SET `ScriptName` = 'boss_baron_silverlaine', `AIName` = '' WHERE `entry` = 3887;
UPDATE `creature_template` SET `ScriptName` = 'boss_commander_springvale', `AIName` = '' WHERE `entry` = 4278;
UPDATE `creature_template` SET `ScriptName` = 'boss_lord_walden', `AIName` = '' WHERE `entry` = 46963;
UPDATE `creature_template` SET `ScriptName` = 'boss_lord_godfrey', `AIName` = '' WHERE `entry` = 46964;
UPDATE `creature_template` SET `ScriptName` = 'npc_sfk_worgen_spirit' WHERE `entry` IN (50851, 50857, 50869, 50834);
UPDATE `creature_template` SET `ScriptName` = 'npc_wailing_guardsman', `AIName` = '' WHERE `entry` = 50613;
UPDATE `creature_template` SET `ScriptName` = 'npc_tormented_officer', `AIName` = '' WHERE `entry` = 50615;

-- Baron Silverlaine's SmartAI row (Veil of Shadow on a 22-35 s timer) is replaced by the C++ script
DELETE FROM `smart_scripts` WHERE `entryorguid` = 3887 AND `source_type` = 0;

-- The encounter helpers cannot be targeted or interacted with by players: summon triggers, the Mystery Toxin, the Pistol Barrage target
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 128, `unit_flags` = `unit_flags` | 0x02000000 WHERE `entry` IN (50503, 50547);
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 128 WHERE `entry` IN (50522, 52065, 51047, 51080, 51085, 50934);
UPDATE `creature_template` SET `AIName` = 'NullCreatureAI' WHERE `entry` = 50522;
-- Forsaken Blightspreader (run 1 deferred its unit_flags2 value)
UPDATE `creature_template` SET `unit_flags2` = 33556480 WHERE `entry` = 47031;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE `ScriptName` IN
('spell_ashbury_asphyxiate', 'spell_ashbury_pain_and_suffering', 'spell_ashbury_dark_archangel_form',
 'spell_sfk_summon_worgen_spirit',
 'spell_sfk_forsaken_ability', 'spell_sfk_unholy_power', 'spell_sfk_unholy_empowerment',
 'spell_walden_toxic_coagulent', 'spell_walden_conjure_poisonous_mixture', 'spell_walden_ice_shards', 'spell_walden_conjure_mystery_toxin', 'spell_walden_toxic_catalyst',
 'spell_godfrey_summon_bloodthirsty_ghouls', 'spell_godfrey_pistol_barrage', 'spell_godfrey_pistol_barrage_aoe', 'spell_godfrey_cursed_bullets',
 'spell_sfk_shield_of_bones');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(93423, 'spell_ashbury_asphyxiate'),
(93581, 'spell_ashbury_pain_and_suffering'),
(93757, 'spell_ashbury_dark_archangel_form'),
(93857, 'spell_sfk_summon_worgen_spirit'),
(7054,  'spell_sfk_forsaken_ability'),
(93686, 'spell_sfk_unholy_power'),
(93844, 'spell_sfk_unholy_empowerment'),
(93617, 'spell_walden_toxic_coagulent'),
(93697, 'spell_walden_conjure_poisonous_mixture'),
(93543, 'spell_walden_ice_shards'),
(93695, 'spell_walden_conjure_mystery_toxin'),
(93689, 'spell_walden_toxic_catalyst'),
(93707, 'spell_godfrey_summon_bloodthirsty_ghouls'),
(93520, 'spell_godfrey_pistol_barrage'),
(96344, 'spell_godfrey_pistol_barrage_aoe'),
(93629, 'spell_godfrey_cursed_bullets'),
(91629, 'spell_sfk_shield_of_bones');

-- The heroic Mystery Toxin spells only hit Lord Walden
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` IN (93599, 93594);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ScriptName`, `Comment`) VALUES
(13, 1, 93599, 0, 0, 31, 0, 3, 46963, 0, 0, 0, '', 'Toxic Coagulant - Target Lord Walden'),
(13, 1, 93594, 0, 0, 31, 0, 3, 46963, 0, 0, 0, '', 'Toxic Catalyst - Target Lord Walden');

-- Boss texts
DELETE FROM `creature_text` WHERE `CreatureID` IN (46962, 3887, 4278, 46963, 46964);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(46964, 0, 0, 'Ivar''s pack failed horribly, so now he sends mercenaries. No matter, your journey ends in agony.', 14, 0, 100, 0, 0, 0, 0, 0, 'Lord Godfrey - Aggro Alliance'),
(46964, 1, 0, 'That bitch Sylvanas sent you too, did she? No matter, your journey ends in agony.', 14, 0, 100, 0, 0, 0, 0, 0, 'Lord Godfrey - Aggro Horde'),
(46964, 2, 0, 'Murder never gets old.', 14, 0, 100, 0, 0, 0, 0, 0, 'Lord Godfrey - Slay 1'),
(46964, 2, 1, 'This is the quality of assassin sent to kill me? Laughable.', 14, 0, 100, 0, 0, 0, 0, 0, 'Lord Godfrey - Slay 2'),
(46964, 3, 0, '|TInterface\\Icons\\INV_FIREARM_2H_RIFLE_CATACLYSM_B_01.BLP:20|t%s begins to cast |cFFFF0000|Hspell:93520|h[Pistol Barrage]|h|r!', 41, 0, 100, 0, 0, 0, 0, 0, 'Lord Godfrey - Pistol Barrage'),
(46964, 4, 0, 'I thank you for the clean death. I would not have done the same...', 14, 0, 100, 0, 0, 0, 0, 0, 'Lord Godfrey - Death'),
(46962, 1, 0, 'Tally ho! The hunt begins!', 14, 0, 100, 0, 0, 0, 0, 0, 'Baron Ashbury - Aggro'),
(46962, 2, 0, 'This is just too easy...', 14, 0, 100, 0, 0, 0, 0, 0, 'Baron Ashbury - Asphyxiate'),
(46962, 3, 0, '|TInterface\\Icons\\spell_holy_healingaura.blp:20|tBaron Ashbury begins to channel |cFFFF0000|Hspell:93468|h''Stay of Execution''|h|r !', 41, 0, 100, 0, 0, 0, 0, 0, 'Baron Ashbury - Announce Stay of Execution'),
(46962, 4, 0, 'HA! Let''s at least keep it interesting.', 14, 0, 100, 0, 0, 0, 0, 0, 'Baron Ashbury - Stay of Execution'),
(46962, 5, 0, 'I grow tired of this hunt... Time to die!', 14, 0, 100, 0, 0, 0, 0, 0, 'Baron Ashbury - Dark Archangel Form'),
(46962, 6, 0, 'Killed by lowly commoners, how droll...', 14, 0, 100, 0, 0, 0, 0, 0, 'Baron Ashbury - Death'),
(3887, 0, 0, 'Leave this accursed place at once!', 14, 0, 100, 0, 0, 0, 0, 0, 'Baron Silverlaine - Aggro'),
(3887, 1, 0, 'This death is only a temporary respite from my curse.', 14, 0, 100, 0, 0, 0, 0, 0, 'Baron Silverlaine - Death'),
(3887, 2, 0, 'I hope your spirit finds solace.', 14, 0, 100, 0, 0, 0, 0, 0, 'Baron Silverlaine - Slay 1'),
(3887, 2, 1, 'May you rest in peace.', 14, 0, 100, 0, 0, 0, 0, 0, 'Baron Silverlaine - Slay 2'),
(4278, 0, 0, 'Intruders in the keep! To arms!', 14, 0, 100, 0, 0, 0, 0, 0, 'Commander Springvale - Aggro'),
(4278, 1, 0, 'Repel the intruders!', 14, 0, 100, 0, 0, 0, 0, 0, 'Commander Springvale - Summon Adds'),
(4278, 2, 0, 'The attackers weaken!', 14, 0, 100, 0, 0, 0, 0, 0, 'Commander Springvale - Slay 1'),
(4278, 2, 1, 'One step closer to victory!', 14, 0, 100, 0, 0, 0, 0, 0, 'Commander Springvale - Slay 2'),
(4278, 3, 0, 'Our vigilance is eternal...', 14, 0, 100, 0, 0, 0, 0, 0, 'Commander Springvale - Death'),
(46963, 0, 0, 'Even here I find myself beset by fools!', 14, 0, 100, 0, 0, 0, 0, 0, 'Lord Walden - Aggro'),
(46963, 1, 0, 'This childish effort ends now!', 14, 0, 100, 0, 0, 0, 0, 0, 'Lord Walden - Slay 1'),
(46963, 1, 1, 'You shall annoy me no longer!', 14, 0, 100, 0, 0, 0, 0, 0, 'Lord Walden - Slay 2'),
(46963, 2, 0, 'My new life was just beginning...', 14, 0, 100, 0, 0, 0, 0, 0, 'Lord Walden - Death'),
(46963, 3, 0, 'This library should prove to be useful to my own research.', 12, 0, 100, 0, 0, 0, 0, 0, 'Lord Walden - Library 1'),
(46963, 3, 1, 'I must give Arugal some credit, his lines of research were quite novel.', 12, 0, 100, 0, 0, 0, 0, 0, 'Lord Walden - Library 2'),
(46963, 3, 2, 'Missing pages, broken equipment, tainted samples! How does someone work in these conditions!', 12, 0, 100, 0, 0, 0, 0, 0, 'Lord Walden - Library 3'),
(46963, 3, 3, 'These notes are horribly organized. I can''t tell if Arugal was brilliant or simply an imbecile.', 12, 0, 100, 0, 0, 0, 0, 0, 'Lord Walden - Library 4');

-- Lord Walden walks the library until engaged: waypoint path 3710370 (creature 371037), stops at nodes 5, 9 and 13 for his intro talk
UPDATE `creature` SET `wander_distance` = 0, `MovementType` = 2, `position_x` = -145.839, `position_y` = 2164.47, `position_z` = 128.5629 WHERE `guid` = 371037;
DELETE FROM `creature_addon` WHERE `guid` = 371037;
INSERT INTO `creature_addon` (`guid`, `PathId`, `SheathState`) VALUES (371037, 3710370, 1);
DELETE FROM `waypoint_path_node` WHERE `PathId` = 3710370;
DELETE FROM `waypoint_path` WHERE `PathId` = 3710370;
INSERT INTO `waypoint_path` (`PathId`, `MoveType`, `Flags`, `Velocity`, `Comment`) VALUES
(3710370, 0, 0, NULL, 'Shadowfang Keep - Lord Walden library patrol');
INSERT INTO `waypoint_path_node` (`PathId`, `NodeId`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `Delay`) VALUES
(3710370, 1, -145.839, 2164.47, 128.5629, NULL, 0),
(3710370, 2, -142.354, 2167.47, 128.4668, NULL, 0),
(3710370, 3, -138.066, 2170.6, 128.5843, NULL, 0),
(3710370, 4, -133.62, 2174.04, 128.9547, NULL, 33),
(3710370, 5, -133.62, 2174.04, 128.9547, 0.01745329, 53609),
(3710370, 6, -142.083, 2174.31, 128.2636, NULL, 0),
(3710370, 7, -142.877, 2176.71, 128.3198, NULL, 0),
(3710370, 8, -142.814, 2180.68, 128.5607, NULL, 0),
(3710370, 9, -141.84, 2183.98, 128.7254, NULL, 47297),
(3710370, 10, -143.854, 2179.6, 128.44, NULL, 0),
(3710370, 11, -145.79, 2174.61, 128.1687, NULL, 0),
(3710370, 12, -147.609, 2169.77, 128.2731, NULL, 0),
(3710370, 13, -150.55, 2161.56, 128.6963, NULL, 46308);
