-- Quest 26297 "The Dawning of a New Day" (Westfall): the Moonbrook Rally.
-- Objective 266967 (26297/1, "Information from Moonbrook Rally gathered") is a monster credit for
-- Shadowy Figure 42680, which had no spawn, no AI and no text; areatrigger 5998 (Moonbrook center,
-- DB2 sphere r20 at -11017.4,1478.5) had no script. The retail chain from DB2: spell 79551
-- "Summon Shadowy Figure" summons 42680 (SummonProperties 2978, OnlyVisibleToSummoner) at its
-- spell_target_position (-11016.2,1478.88,47.78, on the hay wagon) and puts a 300 s dummy aura on
-- the player; 79553 "Banner of the Brotherhood" is the raised pennant. The speech is broadcast_text
-- 42569 ("The rally is about to begin!") and 42570-42577. Zygor: "Watch the dialogue / Stand
-- directly behind the wagon full of hay"; RXP: "wait out the RP".
-- Entering 5998 with 26297 incomplete makes the player cast 79551 (once: aura not present); the
-- personal Shadowy Figure speaks to its summoner only, the crowd cheers, the summoner gets the
-- 42680 credit and the figure despawns. Idempotent.
-- Shadowy Figure 42680: SmartAI
-- areatrigger 5998 -> SmartAI (source_type 2)
-- Only a player on 26297 (incomplete) starts the rally
-- The speech (broadcast_text 42569-42577), personal to the summoner (TextRange 5)

DELETE FROM `areatrigger_scripts` WHERE `entry`=5998;
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(5998, 'SmartTrigger');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=5998;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 5998, 2, 0, 47, 0, 26297, 8, 0, '', 'Moonbrook Center rally - invoker has quest 26297 incomplete');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=42680;

DELETE FROM `creature_text` WHERE `CreatureID`=42680;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(42680, 0, 0, 'The rally is about to begin!', 42, 0, 100, 0, 42569, 5, 'Shadowy Figure - Moonbrook Rally'),
(42680, 1, 0, 'Gather, brothers and sisters! Come, all, and listen!', 14, 7, 100, 22, 42570, 5, 'Shadowy Figure - Moonbrook Rally'),
(42680, 2, 0, 'Brothers. Sisters. We are ABANDONED - the orphaned children of Stormwind.', 14, 7, 100, 5, 42571, 5, 'Shadowy Figure - Moonbrook Rally'),
(42680, 3, 0, 'Our "king" sits atop his throne made of gold and shrugs at our plight!', 14, 7, 100, 1, 42572, 5, 'Shadowy Figure - Moonbrook Rally'),
(42680, 4, 0, 'Meanwhile, our children die of starvation on these very streets!', 14, 7, 100, 1, 42573, 5, 'Shadowy Figure - Moonbrook Rally'),
(42680, 5, 0, 'HIS war, not ours, cost us our livelihood. WE paid for the Alliance\'s victories with our blood and the blood of our loved ones!', 14, 7, 100, 15, 42574, 5, 'Shadowy Figure - Moonbrook Rally'),
(42680, 6, 0, 'The time has come, brothers and sisters, to stop this injustice!', 14, 7, 100, 5, 42575, 5, 'Shadowy Figure - Moonbrook Rally'),
(42680, 7, 0, 'The government of Stormwind, of the ALLIANCE, must be made accountable for what it has done to us!', 14, 7, 100, 1, 42576, 5, 'Shadowy Figure - Moonbrook Rally'),
(42680, 8, 0, 'Today, we are reborn! Today, we take a stand as men and women, not nameless, faceless numbers!', 14, 7, 100, 5, 42577, 5, 'Shadowy Figure - Moonbrook Rally');

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((5998, 2), (42680, 0), (4268000, 9));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param3`, `comment`) VALUES
(5998, 2, 0, 0, 46, 0, 0, 134, 79551, 32, 7, 0, 0, 'Moonbrook Center - On areatrigger enter (26297 incomplete) - Invoker casts Summon Shadowy Figure (aura not present)'),
(42680, 0, 0, 1, 54, 0, 0, 80, 4268000, 0, 1, 0, 0, 'Shadowy Figure - On just summoned - Run the Moonbrook Rally speech'),
(42680, 0, 1, 2, 61, 0, 0, 144, 1, 0, 1, 0, 0, 'Shadowy Figure - Linked - Set immune to players'),
(42680, 0, 2, 3, 61, 0, 0, 145, 1, 0, 1, 0, 0, 'Shadowy Figure - Linked - Set immune to NPCs'),
(42680, 0, 3, 0, 61, 0, 0, 8, 0, 0, 1, 0, 0, 'Shadowy Figure - Linked - Set react state passive'),
(4268000, 9, 0, 0, 0, 1000, 1000, 1, 0, 0, 23, 0, 0, 'Shadowy Figure - Rally - Talk 0 to summoner (The rally is about to begin!)'),
(4268000, 9, 1, 0, 0, 2000, 2000, 1, 1, 0, 23, 0, 0, 'Shadowy Figure - Rally - Talk 1 to summoner'),
(4268000, 9, 2, 0, 0, 4000, 4000, 1, 2, 0, 23, 0, 0, 'Shadowy Figure - Rally - Talk 2 to summoner'),
(4268000, 9, 3, 0, 0, 5500, 5500, 1, 3, 0, 23, 0, 0, 'Shadowy Figure - Rally - Talk 3 to summoner'),
(4268000, 9, 4, 0, 0, 5000, 5000, 1, 4, 0, 23, 0, 0, 'Shadowy Figure - Rally - Talk 4 to summoner'),
(4268000, 9, 5, 0, 0, 5500, 5500, 1, 5, 0, 23, 0, 0, 'Shadowy Figure - Rally - Talk 5 to summoner'),
(4268000, 9, 6, 0, 0, 5500, 5500, 1, 6, 0, 23, 0, 0, 'Shadowy Figure - Rally - Talk 6 to summoner'),
(4268000, 9, 7, 0, 0, 5500, 5500, 1, 7, 0, 23, 0, 0, 'Shadowy Figure - Rally - Talk 7 to summoner'),
(4268000, 9, 8, 0, 0, 5500, 5500, 1, 8, 0, 23, 0, 0, 'Shadowy Figure - Rally - Talk 8 to summoner (Today, we are reborn!)'),
(4268000, 9, 9, 0, 0, 1000, 1000, 11, 79553, 0, 1, 0, 0, 'Shadowy Figure - Rally - Cast Banner of the Brotherhood'),
(4268000, 9, 10, 0, 0, 0, 0, 5, 4, 0, 9, 42384, 30, 'Shadowy Figure - Rally - Homeless Stormwind Citizens within 30 yd cheer'),
(4268000, 9, 11, 0, 0, 0, 0, 5, 4, 0, 9, 42386, 30, 'Shadowy Figure - Rally - Homeless Stormwind Citizens (female) within 30 yd cheer'),
(4268000, 9, 12, 0, 0, 3000, 3000, 33, 42680, 0, 23, 0, 0, 'Shadowy Figure - Rally - Quest credit 26297/1 to summoner'),
(4268000, 9, 13, 0, 0, 0, 0, 28, 79551, 0, 23, 0, 0, 'Shadowy Figure - Rally - Remove Summon Shadowy Figure aura from summoner'),
(4268000, 9, 14, 0, 0, 2000, 2000, 41, 0, 0, 1, 0, 0, 'Shadowy Figure - Rally - Despawn');
