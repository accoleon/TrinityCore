-- Quest 66337 Stormbreaker (Ohn'ahran Plains): Gerithus 195136 (objective 430338 'Speak to Gerithus') and Merithra 188150 (the ender).
-- Gerithus: the spawn beside Koroleth's camp, the gossip flag and the SmartAI gossip-hello kill credit the objective needs.
-- Spawn and script from LoreWalkerTDB1215 (creature guid 40143431, smart_scripts 195136 event 64 -> action 33);
-- its waypoint/spellclick rows (events 73, 61, 40) are not ported: nothing here starts them.
-- Merithra 188150, the quest's ender (creature_questender), had no spawn: LoreWalkerTDB1215 guid 40143432's position,
-- in phase 0 (its PhaseId 46876 is not in Phase.db2).
-- Spawn
-- Gossip flag: the gossip hello is what credits 'Speak to Gerithus'
-- On gossip hello: kill credit 195136 to the invoker

DELETE FROM `creature` WHERE `guid` IN (99467477, 99467478);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99467477, 195136, 2444, -575.946, 5119.84, -0.087294, 1.71197, 300),
(99467478, 188150, 2444, -1020.73, 4886.88, 1.12237, 4.83346, 300);

UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=195136;

DELETE FROM `smart_scripts` WHERE `entryorguid`=195136 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(195136, 0, 0, 0, 64, 33, 195136, 7, 'Gerithus - On gossip hello - Quest credit \'Speak to Gerithus\' (66337)');
