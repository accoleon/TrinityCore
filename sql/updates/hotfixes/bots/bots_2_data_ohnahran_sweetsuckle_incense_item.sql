-- A quest item whose Item.db2 row (class 12, quest) has no ItemSparse.db2 row and no hotfixes.item_sparse row:
-- the core reports "item does not exist" and a spell that creates it fails. The row below gives it a template as
-- a quest item (flags of the other Ohn'ahran Plains quest items), stack 20, no sale value. Name: the Zygor guide's.

DELETE FROM `hotfix_data` WHERE `Id`=1490101;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(1490101, 1490101, 2442913102, 198981, 1, 69497);

DELETE FROM `item_sparse` WHERE `ID`=198981;
INSERT INTO `item_sparse` (`ID`, `Description`, `Display3`, `Display2`, `Display1`, `Display`, `ExpansionID`, `StatModifierBonusStat1`, `StatModifierBonusStat2`, `StatModifierBonusStat3`, `StatModifierBonusStat4`, `StatModifierBonusStat5`, `StatModifierBonusStat6`, `StatModifierBonusStat7`, `StatModifierBonusStat8`, `StatModifierBonusStat9`, `StatModifierBonusStat10`, `Stackable`, `MaxCount`, `AllowableRace1`, `AllowableRace2`, `VendorStackCount`, `PriceVariance`, `PriceRandomValue`, `Flags1`, `Flags2`, `ItemSquishEraID`, `ItemLevel`, `AllowableClass`, `Bonding`, `RequiredLevel`, `OverallQualityID`, `VerifiedBuild`) VALUES
(198981, '', '', '', '', 'Sweetsuckle Incense', 9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 20, 20, -1, -1, 1, 1, 1.0014, 67648, 8192, 2, 1, -1, 4, 1, 1, 69497);
