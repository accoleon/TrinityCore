-- The Chieftain's Beads (128340): Item.db2 has the quest item, ItemSparse.db2 has no row for it. The row below gives it a
-- template that starts quest 38146. Its flags are those of the other quest items without a record; its name is the quest's.

DELETE FROM `hotfix_data` WHERE `Id`=1490201;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(1490201, 1490201, 2442913102, 128340, 1, 69497);

DELETE FROM `item_sparse` WHERE `ID`=128340;
INSERT INTO `item_sparse` (`ID`, `Description`, `Display3`, `Display2`, `Display1`, `Display`, `ExpansionID`, `StatModifierBonusStat1`, `StatModifierBonusStat2`, `StatModifierBonusStat3`, `StatModifierBonusStat4`, `StatModifierBonusStat5`, `StatModifierBonusStat6`, `StatModifierBonusStat7`, `StatModifierBonusStat8`, `StatModifierBonusStat9`, `StatModifierBonusStat10`, `Stackable`, `MaxCount`, `AllowableRace1`, `AllowableRace2`, `VendorStackCount`, `PriceVariance`, `PriceRandomValue`, `Flags1`, `Flags2`, `ItemSquishEraID`, `ItemLevel`, `AllowableClass`, `Bonding`, `RequiredLevel`, `OverallQualityID`, `StartQuestID`, `VerifiedBuild`) VALUES
(128340, '', '', '', '', 'The Chieftain''s Beads', 6, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1, 1, -1, -1, 1, 1, 1.0014, 67648, 8192, 2, 1, -1, 4, 1, 1, 38146, 69497);
