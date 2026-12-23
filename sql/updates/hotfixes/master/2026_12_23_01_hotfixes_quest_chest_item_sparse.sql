-- A quest chest loot item with an Item.db2 row and no ItemSparse row has no item template, so the loot loader
-- skips its row. An item_sparse clone of a plain quest item gives it one.

DELETE FROM `item_sparse` WHERE `ID` = 213157;
DROP TEMPORARY TABLE IF EXISTS `tmp_item_sparse_proto`;
CREATE TEMPORARY TABLE `tmp_item_sparse_proto` AS SELECT * FROM `item_sparse` WHERE `ID` = 265695;
UPDATE `tmp_item_sparse_proto` SET `ID` = 213157, `Display` = 'Ashenfold', `Description` = '', `Stackable` = 20, `MaxCount` = 20, `Flags1` = 67648, `Flags2` = 8192, `Bonding` = 4, `OverallQualityID` = 1, `ExpansionID` = 9, `VerifiedBuild` = 69497;
INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;
DROP TEMPORARY TABLE `tmp_item_sparse_proto`;

DELETE FROM `hotfix_data` WHERE `Id` = 1996001;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(1996001, 1996001, 2442913102, 213157, 1, 69497);
