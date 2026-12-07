-- Ohn'ahran Plains quest items whose Item.db2 row (class 12, quest) has no ItemSparse.db2 row and no
-- hotfixes.item_sparse row: the core reports "item does not exist" and skips their loot rows. The rows
-- below give them a template as quest items (flags of 191055 Camp Provisions), stack 20, no sale value.
-- Names: the Zygor guide's item names; 198460 from its quest objective text.
DELETE FROM `item_sparse` WHERE `ID` IN (191101, 191102, 191103, 191085, 198460);
DROP TEMPORARY TABLE IF EXISTS `tmp_item_sparse_proto`;
CREATE TEMPORARY TABLE `tmp_item_sparse_proto` AS SELECT * FROM `item_sparse` WHERE `ID`=265695;
UPDATE `tmp_item_sparse_proto` SET `ID`=191101, `Display`='River Reeds', `Description`='', `Stackable`=20, `MaxCount`=20,
 `Flags1`=67648, `Flags2`=8192, `Bonding`=4, `OverallQualityID`=1, `ExpansionID`=9, `VerifiedBuild`=69497;
INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;
UPDATE `tmp_item_sparse_proto` SET `ID`=191102, `Display`='Fowl Tailfeathers';
INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;
UPDATE `tmp_item_sparse_proto` SET `ID`=191103, `Display`='Salamanther Heart';
INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;
UPDATE `tmp_item_sparse_proto` SET `ID`=191085, `Display`='Perfectly Tender Turtle Meat';
INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;
UPDATE `tmp_item_sparse_proto` SET `ID`=198460, `Display`='Flyspawn Beetle Parts';
INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;
DROP TEMPORARY TABLE `tmp_item_sparse_proto`;

DELETE FROM `hotfix_data` WHERE `Id` BETWEEN 1484101 AND 1484105;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(1484101, 1484101, 2442913102, 191101, 1, 69497),
(1484102, 1484102, 2442913102, 191102, 1, 69497),
(1484103, 1484103, 2442913102, 191103, 1, 69497),
(1484104, 1484104, 2442913102, 191085, 1, 69497),
(1484105, 1484105, 2442913102, 198460, 1, 69497);
