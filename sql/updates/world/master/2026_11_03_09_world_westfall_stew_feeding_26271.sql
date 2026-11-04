-- ---------------------------------------------------------------------------
-- Quest 26271 "Feeding the Hungry and the Hopeless" (Westfall).
--
-- Objective 265535 is QUEST_OBJECTIVE_MONSTER 42617 x20 ("Westfall Homeless fed").
-- The quest item 57991 "Westfall Stew" casts 79450, whose only effect is
-- SPELL_EFFECT_SUMMON (28) of creature 42617 "Westfall Stew" at DEST_CASTER_FRONT
-- (SummonProperties 2461, spell duration 30 s). Nothing in this world DB reacts to
-- that pot: 42617 has no AIName, and the homeless around Sentinel Hill
-- (42383 Transient, 42384/42386 Homeless Stormwind Citizen, 42391 West Plains
-- Drifter - the four the guide and the quest text name) carry SmartAI only for
-- quest 26209's gossip (ids 0-4, 2026_09_26_02_world_quest_26209.sql). So no
-- player could ever be credited.
--
-- 79451 "Full Belly" is a self-cast dummy aura (SPELL_AURA_DUMMY, 120 s): the mark
-- of a homeless that has eaten.
--
-- The chain, as the reference SmartAI of the 5.4.8 cores has it (LoA-Pandaria
-- 2021_12_21_01_world_sai_Full_548.sql, entries 42384/42386/42617):
--
--   1. the stew, on SMART_EVENT_JUST_SUMMONED (54), SMART_ACTION_SET_DATA (45)
--      31 = 32 on every homeless within 8 yd (SMART_TARGET_CREATURE_DISTANCE 11,
--      maxSize 0 = all) - one row per homeless entry;
--   2. a homeless, on SMART_EVENT_DATA_SET (38) 31 = 32, sets 33 = 34 back on the
--      stew and (linked) casts 79451 on itself;
--   3. the stew, on data 33 = 34, credits 42617 (SMART_ACTION_CALL_KILLEDMONSTER 33).
--
-- Differences from the reference:
--   * all four homeless entries, not only 42384/42386;
--   * step 2 answers the *invoker* (SMART_TARGET_ACTION_INVOKER 7): SmartAI::SetData
--     passes the stew that set the data as the invoker (SmartScript.cpp
--     SMART_ACTION_SET_DATA -> SmartAI::SetData(field, data, me)), so the homeless
--     answers that pot only - the reference's "every 42617 within 6 yd" credited
--     each nearby player's stew as well;
--   * step 2 is gated on the homeless NOT having 79451 (conditions source 22,
--     SourceGroup = id + 1, ConditionTarget 1 = the homeless itself,
--     ConditionMgr::IsObjectMeetingSmartEventConditions): a fed homeless does not
--     credit again until its Full Belly runs out (120 s);
--   * step 3 credits the stew's summoner (SMART_TARGET_OWNER_OR_SUMMONER 23: the
--     owner GUID, else TempSummon::GetSummoner) instead of the reference's target
--     21 (the closest player within 10 yd, whoever that is).
--
-- One homeless fed = one credit; one pot feeds every hungry homeless within 8 yd.
-- All statements are idempotent: each DELETE removes exactly the rows below.
-- ---------------------------------------------------------------------------

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 42617;

DELETE FROM `smart_scripts` WHERE `entryorguid` = 42617 AND `source_type` = 0 AND `id` BETWEEN 0 AND 4;
DELETE FROM `smart_scripts`
WHERE `entryorguid` IN (42383, 42384, 42386, 42391) AND `source_type` = 0 AND `id` IN (5, 6);

INSERT INTO `smart_scripts`
(`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`,
 `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`,
 `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_param2`,
 `comment`) VALUES
-- 42617 Westfall Stew
(42617, 0, 0, 0, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, 45, 31, 32, 0, 11, 42383, 8, 'Westfall Stew - On just summoned - set data 31 32 on Transient within 8 yd'),
(42617, 0, 1, 0, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, 45, 31, 32, 0, 11, 42384, 8, 'Westfall Stew - On just summoned - set data 31 32 on Homeless Stormwind Citizen within 8 yd'),
(42617, 0, 2, 0, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, 45, 31, 32, 0, 11, 42386, 8, 'Westfall Stew - On just summoned - set data 31 32 on Homeless Stormwind Citizen within 8 yd'),
(42617, 0, 3, 0, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, 45, 31, 32, 0, 11, 42391, 8, 'Westfall Stew - On just summoned - set data 31 32 on West Plains Drifter within 8 yd'),
(42617, 0, 4, 0, '', 38, 0, 100, 0, 33, 34, 0, 0, 0, 33, 42617, 0, 0, 23, 0, 0, 'Westfall Stew - On data 33 34 (a homeless ate) - kill credit 42617 to the summoner (quest 26271)'),
-- the homeless: answer the pot that set the data, then mark themselves fed
(42383, 0, 5, 6, '', 38, 0, 100, 0, 31, 32, 0, 0, 0, 45, 33, 34, 0, 7, 0, 0, 'Transient - On data 31 32 (stew nearby, not Full Belly) - set data 33 34 on the stew'),
(42383, 0, 6, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, 11, 79451, 2, 0, 1, 0, 0, 'Transient - Linked - cast Full Belly on self'),
(42384, 0, 5, 6, '', 38, 0, 100, 0, 31, 32, 0, 0, 0, 45, 33, 34, 0, 7, 0, 0, 'Homeless Stormwind Citizen - On data 31 32 (stew nearby, not Full Belly) - set data 33 34 on the stew'),
(42384, 0, 6, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, 11, 79451, 2, 0, 1, 0, 0, 'Homeless Stormwind Citizen - Linked - cast Full Belly on self'),
(42386, 0, 5, 6, '', 38, 0, 100, 0, 31, 32, 0, 0, 0, 45, 33, 34, 0, 7, 0, 0, 'Homeless Stormwind Citizen - On data 31 32 (stew nearby, not Full Belly) - set data 33 34 on the stew'),
(42386, 0, 6, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, 11, 79451, 2, 0, 1, 0, 0, 'Homeless Stormwind Citizen - Linked - cast Full Belly on self'),
(42391, 0, 5, 6, '', 38, 0, 100, 0, 31, 32, 0, 0, 0, 45, 33, 34, 0, 7, 0, 0, 'West Plains Drifter - On data 31 32 (stew nearby, not Full Belly) - set data 33 34 on the stew'),
(42391, 0, 6, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, 11, 79451, 2, 0, 1, 0, 0, 'West Plains Drifter - Linked - cast Full Belly on self');

-- A homeless already wearing Full Belly does not eat (or credit) again.
DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 6 AND `SourceEntry` IN (42383, 42384, 42386, 42391) AND `SourceId` = 0;

INSERT INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
 `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 6, 42383, 0, 0, 1, 1, 79451, 0, 0, 1, 'Transient - SAI event 5 only when not Full Belly (quest 26271)'),
(22, 6, 42384, 0, 0, 1, 1, 79451, 0, 0, 1, 'Homeless Stormwind Citizen - SAI event 5 only when not Full Belly (quest 26271)'),
(22, 6, 42386, 0, 0, 1, 1, 79451, 0, 0, 1, 'Homeless Stormwind Citizen - SAI event 5 only when not Full Belly (quest 26271)'),
(22, 6, 42391, 0, 0, 1, 1, 79451, 0, 0, 1, 'West Plains Drifter - SAI event 5 only when not Full Belly (quest 26271)');
