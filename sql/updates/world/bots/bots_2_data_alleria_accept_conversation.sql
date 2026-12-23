-- the 48962 accept line 142599 is a Conversation (ConversationLine 14646) with the follower 130919 as actor, so the player sees 'Alleria Windrunner'
-- Replaces the creature_text say from 2026_10_15_02.
-- id 905304 is invented (fork convention 905xxx) because retail's conversation id for line 14646 is unknown
-- accept 48962 -> create the conversation with the player as creator (SMART_ACTION_CREATE_CONVERSATION, target invoker)

DELETE FROM `conversation_actors` WHERE `ConversationId`=905304;
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `Idx`) VALUES
(905304, 61831, 0);

DELETE FROM `conversation_line_template` WHERE `Id`=14646;
INSERT INTO `conversation_line_template` (`Id`) VALUES
(14646);
