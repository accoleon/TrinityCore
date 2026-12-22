-- Den of Nalorakk: Loa Speaker Nanea warns of the winds as the party enters Enduring Winter, "Seasons in de loa's mind are
-- changin'. All you can do is take shelter from de rising winds." (broadcast_text 297481, ConversationLine 85555). Retail's
-- conversation id is not known: a private id, as the dungeon's other conversations. Started by instance_den_of_nalorakk.cpp.
DELETE FROM `conversation_template` WHERE `Id`=921924;
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`TextureKitId`,`Flags`,`ScriptName`,`VerifiedBuild`) VALUES
(921924,85555,0,0,'',0);
DELETE FROM `conversation_line_template` WHERE `Id`=85555;
INSERT INTO `conversation_line_template` (`Id`,`UiCameraID`,`ActorIdx`,`Flags`,`ChatType`,`VerifiedBuild`) VALUES
(85555,0,0,0,0,0);
