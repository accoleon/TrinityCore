-- A quest loot item with an Item.db2 row and no ItemSparse row has no item template, so the loot loader skips
-- its row. An item_sparse clone of a plain quest item, with no flags of its own, gives it one.

DELETE FROM `item_sparse` WHERE `ID` = 224550;
DROP TEMPORARY TABLE IF EXISTS `tmp_item_sparse_proto`;
CREATE TEMPORARY TABLE `tmp_item_sparse_proto` AS SELECT * FROM `item_sparse` WHERE `ID` = 265695;
UPDATE `tmp_item_sparse_proto` SET `ID` = 224550, `Display` = 'Tempered Placard', `Description` = '', `Stackable` = 1, `MaxCount` = 1, `Flags1` = 0, `Flags2` = 0, `Bonding` = 4, `OverallQualityID` = 1, `ExpansionID` = 10, `VerifiedBuild` = 69497;
INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;
DROP TEMPORARY TABLE `tmp_item_sparse_proto`;

DELETE FROM `hotfix_data` WHERE `Id` = 2000001;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(2000001, 2000001, 2442913102, 224550, 1, 69497);
