-- Item 552: the 48962 accept line 142599 is a Conversation (ConversationLine 14646) with the follower 130919 as actor, so the player sees 'Alleria Windrunner'
-- (user decision 2026-10-15). Replaces the creature_text say from 2026_10_15_02.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 130919 AND `source_type` = 0 AND `id` = 4;
DELETE FROM `creature_text` WHERE `CreatureID` = 130919;

-- id 905304 is invented (fork convention 905xxx) because retail's conversation id for line 14646 is unknown
DELETE FROM `conversation_template` WHERE `Id` = 905304;
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(905304, 14646, 0, 0, 'conversation_high_elf_ranger_to_ghostlands', 0);
DELETE FROM `conversation_actors` WHERE `ConversationId` = 905304;
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(905304, 61831, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `conversation_line_template` WHERE `Id` = 14646;
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(14646, 0, 0, 0, 0, 0);

-- accept 48962 -> create the conversation with the player as creator (SMART_ACTION_CREATE_CONVERSATION, target invoker)
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(130919, 0, 4, 0, 19, 0, 100, 0, 48962, 143, 905304, 7, 'High Elf Ranger - on accept 48962 - create conversation 905304 (line 14646 / 142599)');
