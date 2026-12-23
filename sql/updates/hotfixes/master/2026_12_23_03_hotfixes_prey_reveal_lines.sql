-- Astalor Bloodsworn's lines when the target of a Prey hunt is revealed. The client data has the texts and voices and no ConversationLine
-- for them, so the ids are the server's own. BroadcastTextDuration has no rows for them either: 6 s is an estimate from videos, where the
-- head stays 8 to 9 s and closes about 2 s after the line's end.
-- ConversationLine TableHash 0x36A094C7.
DELETE FROM `conversation_line` WHERE `ID` BETWEEN 120001 AND 120005;
INSERT INTO `conversation_line` (`ID`, `BroadcastTextID`, `Unused1020`, `SpellVisualKitID`, `AdditionalDuration`, `NextConversationLineID`, `AnimKitID`, `SpeechType`, `StartAnimation`, `EndAnimation`, `VerifiedBuild`) VALUES
(120001, 292986, 0, 0, 6000, 0, 0, 0, 60, 60, 69497),
(120002, 292987, 0, 0, 6000, 0, 0, 0, 60, 60, 69497),
(120003, 292989, 0, 0, 6000, 0, 0, 0, 60, 60, 69497),
(120004, 292990, 0, 0, 6000, 0, 0, 0, 60, 60, 69497),
(120005, 292991, 0, 0, 6000, 0, 0, 0, 60, 60, 69497);
DELETE FROM `hotfix_data` WHERE `Id` = 2000010;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(2000010, 2000010, 0x36A094C7, 120001, 1, 69497),
(2000010, 2000010, 0x36A094C7, 120002, 1, 69497),
(2000010, 2000010, 0x36A094C7, 120003, 1, 69497),
(2000010, 2000010, 0x36A094C7, 120004, 1, 69497),
(2000010, 2000010, 0x36A094C7, 120005, 1, 69497);
