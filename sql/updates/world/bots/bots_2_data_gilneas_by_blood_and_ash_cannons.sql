-- Gilneas City, quests 14212 "Sacrifices" and 14218 "By Blood and Ash".
-- A Bloodfang Stalker 35229 hit by Crowley's Horse's Throw Torch 67063 is credited (SmartAI id 2) and
-- burns off 3 s later instead of chasing the rider to the cathedral
-- (RoleplayCore npc_bloodfang_stalker_35229::SpellHit: KilledMonsterCredit + DespawnOrUnsummon(3000ms)).
-- Rebel Cannon 35317 (the 14218 vehicle): rooted, evades when its gunner leaves, and burns off a
-- stalker that reaches it (npc_gilneas_rebel_cannon; LoA-Pandaria v1.0.4 SmartAI 35317 ids 0-1,
-- RoleplayCore npc_rebel_cannon_35317).
-- Rebel Cannon Effect 67278 hits Bloodfang Stalkers only (LoA-Pandaria v1.0.4 conditions row).

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=7 AND `SourceEntry`=67278;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 7, 67278, 0, 0, 31, 0, 3, 35229, 0, '', 'Rebel Cannon Effect - Bloodfang Stalker');

UPDATE `creature_template` SET `npcflag`=16777216, `ScriptName`='npc_gilneas_rebel_cannon' WHERE `entry`=35317;

DELETE FROM `smart_scripts` WHERE `entryorguid`=35229 AND `source_type`=0 AND `id`=3 AND `link`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(35229, 0, 3, 0, 8, 67063, 41, 3000, 1, 'Bloodfang Stalker - On Spellhit Throw Torch - Despawn In 3000 ms');
