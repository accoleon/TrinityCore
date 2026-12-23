-- A quest loot item with an Item.db2 row and no ItemSparse row has no item template, so the loot loader skips
-- its row. An item_sparse clone of a plain quest item, with no flags of its own, gives it one.

DELETE FROM `hotfix_data` WHERE `Id`=2000001;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(2000001, 2000001, 2442913102, 224550, 1, 69497);

DELETE FROM `item_sparse` WHERE `ID`=224550;
INSERT INTO `item_sparse` (`ID`, `Description`, `Display3`, `Display2`, `Display1`, `Display`, `ExpansionID`, `StatModifierBonusStat1`, `StatModifierBonusStat2`, `StatModifierBonusStat3`, `StatModifierBonusStat4`, `StatModifierBonusStat5`, `StatModifierBonusStat6`, `StatModifierBonusStat7`, `StatModifierBonusStat8`, `StatModifierBonusStat9`, `StatModifierBonusStat10`, `Stackable`, `MaxCount`, `AllowableRace1`, `AllowableRace2`, `VendorStackCount`, `PriceVariance`, `PriceRandomValue`, `ItemSquishEraID`, `ItemLevel`, `AllowableClass`, `Bonding`, `RequiredLevel`, `OverallQualityID`, `VerifiedBuild`) VALUES
(224550, '', '', '', '', 'Tempered Placard', 10, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1, 1, -1, -1, 1, 1, 1.0014, 2, 1, -1, 4, 1, 1, 69497);
