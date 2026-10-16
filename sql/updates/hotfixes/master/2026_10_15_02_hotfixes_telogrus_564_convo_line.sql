-- Item 564: ConversationLine 15164 (142660 'A minor setback' -> 15165 142689 'There! Durzaan is using those forges') is split so that
-- the first line plays at Nhr'ghesh's death and the second after the portal 3 landing: 15164 ends the chain (Next = 0), 15165 is a
-- conversation of its own (world conversation_template 905311). Row copied from the client DB2, only NextConversationLineID changes.
-- ConversationLine TableHash 0x36A094C7.
DELETE FROM `conversation_line` WHERE `ID` = 15164;
INSERT INTO `conversation_line` (`ID`, `BroadcastTextID`, `Unused1020`, `SpellVisualKitID`, `AdditionalDuration`, `NextConversationLineID`, `AnimKitID`, `SpeechType`, `StartAnimation`, `EndAnimation`, `VerifiedBuild`) VALUES
(15164, 142660, 0, 0, 1000, 0, 0, 0, 60, 60, 69497);
DELETE FROM `hotfix_data` WHERE `Id` = 1325709;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(1325709, 1325709, 0x36A094C7, 15164, 1, 69497);
