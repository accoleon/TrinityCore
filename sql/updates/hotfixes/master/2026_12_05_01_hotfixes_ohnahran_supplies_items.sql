-- Quest 65802 (Supplies for the Journey) collects item 191055 (Camp Provisions) and 192812 (Feralbloom Pod). Item.db2
-- holds both as quest-class items, ItemSparse.db2 holds neither and hotfixes.item_sparse has no row, so the core
-- reports "item does not exist" and skips their loot rows. The rows below give them a template: quest items
-- (flags as Oathstone Fragment 191131), stack 20, no sale value. 191055 already has its hotfix_data row.
DELETE FROM `item_sparse` WHERE `ID` IN (191055, 192812);
DROP TEMPORARY TABLE IF EXISTS `tmp_item_sparse_proto`;
CREATE TEMPORARY TABLE `tmp_item_sparse_proto` AS SELECT * FROM `item_sparse` WHERE `ID`=265695;
UPDATE `tmp_item_sparse_proto` SET `ID`=191055, `Display`='Camp Provisions', `Description`='', `Stackable`=20, `MaxCount`=20,
 `Flags1`=67648, `Flags2`=8192, `Bonding`=4, `OverallQualityID`=1, `ExpansionID`=9, `VerifiedBuild`=69497;
INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;
UPDATE `tmp_item_sparse_proto` SET `ID`=192812, `Display`='Feralbloom Pod';
INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;
DROP TEMPORARY TABLE `tmp_item_sparse_proto`;

DELETE FROM `hotfix_data` WHERE `Id`=1325710;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(1325710, 1325710, 4030871717, 192812, 1, 69497);
