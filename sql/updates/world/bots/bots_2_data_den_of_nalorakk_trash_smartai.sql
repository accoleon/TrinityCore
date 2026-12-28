-- Den of Nalorakk (map 2825): SmartAI drafts from tools/spawn-recon spec.json (timings: mythic+ logs).
-- Drafted: reviewed abilities (confirmed true) with n >= 5 casts, or edited. Adopt in a slice like any migration.
-- Starvation Effigy 245567 (SummonProperties 4873: Faction 0, no UseSummonerFaction) and Volatile Totem 272074 keep their
-- template faction 35 when summoned (TempSummon::InitStats), so Insatiable Hunger 1238801 / Volatile Flames 1309931
-- (UNIT_SRC_AREA_ENEMY) find no enemy and players cannot attack them. Magma Totem 248666 needs no change: SummonProperties
-- 5066 has UseSummonerFaction, so it takes the Ruthless Totemcaller's faction 16. Area damage does not reach a Magma Totem
-- (creature_immunities 1771, Immune to AoE): in the Mythic+ logs the area abilities that strike the creatures around one never strike it.
-- Mother's Wrath 1238053 (effects 0-2, UNIT_DEST_AREA_ENTRY) and Bestial Wrath 1246860 (effect 1) pick their area targets by creature entry.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND (`SourceGroup`, `SourceEntry`) IN ((2, 1246860), (7, 1238053));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 2, 1246860, 0, 0, 31, 0, 3, 245190, 0, '', 'Bestial Wrath effect 1 - implicit target - Loyal Saberfang'),
(13, 7, 1238053, 0, 0, 31, 0, 3, 241808, 0, '', 'Mother\'s Wrath - implicit target - Territorial Matriarch');

-- Matriarch's Vigil 1241219, the buff that tells of Mother's Wrath: she carries it from her spawn to her death. It has no effect of its own.
DELETE FROM `creature_template_addon` WHERE `entry`=241808;
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES
(241808, '1241219');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (241809, 241814, 241816, 245139, 245145);
UPDATE `creature_template` SET `AIName`='SmartAI', `CreatureImmunitiesId`=-172 WHERE `entry`=245146;
UPDATE `creature_template` SET `faction`=16, `AIName`='SmartAI', `CreatureImmunitiesId`=-172 WHERE `entry`=245567;
UPDATE `creature_template` SET `faction`=35, `AIName`='SmartAI', `CreatureImmunitiesId`=1771 WHERE `entry`=248666;

DELETE FROM `smart_scripts` WHERE `entryorguid`=241809 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(241809, 0, 0, 0, 6, 11, 1238053, 2, 1, 'Curious Yearling - On Death - Cast \'Mother\'s Wrath\' (mythic+ logs n 480 casts/480 units; mdt,db2,wcl,wowhead)');

-- The Curious Yearlings of the snow field's first and third Territorial Matriarch (12195022, 12195041) are not linked to her: most logged keys
-- at high levels fight her while they stay at their spawns. They fight only when they are hit.
-- A creature with rows of its own spawn runs none of its entry's, so Mother's Wrath is repeated here.
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-12195023, -12195024, -12195042, -12195043) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(-12195023, 0, 0, 0, 6, 11, 1238053, 2, 1, 'Curious Yearling - On Death - Cast \'Mother\'s Wrath\''),
(-12195023, 0, 1, 0, 25, 8, 1, 0, 1, 'Curious Yearling - On Reset - Set Reactstate Defensive'),
(-12195024, 0, 0, 0, 6, 11, 1238053, 2, 1, 'Curious Yearling - On Death - Cast \'Mother\'s Wrath\''),
(-12195024, 0, 1, 0, 25, 8, 1, 0, 1, 'Curious Yearling - On Reset - Set Reactstate Defensive'),
(-12195042, 0, 0, 0, 6, 11, 1238053, 2, 1, 'Curious Yearling - On Death - Cast \'Mother\'s Wrath\''),
(-12195042, 0, 1, 0, 25, 8, 1, 0, 1, 'Curious Yearling - On Reset - Set Reactstate Defensive'),
(-12195043, 0, 0, 0, 6, 11, 1238053, 2, 1, 'Curious Yearling - On Death - Cast \'Mother\'s Wrath\''),
(-12195043, 0, 1, 0, 25, 8, 1, 0, 1, 'Curious Yearling - On Reset - Set Reactstate Defensive');
