-- A quest item whose Item.db2 row (class 12, quest) has no ItemSparse.db2 row and no hotfixes.item_sparse row:
-- the core reports "item does not exist" and a spell that creates it fails. The row below gives it a template as
-- a quest item (flags of the other Ohn'ahran Plains quest items), stack 20, no sale value. Name: the Zygor guide's.
DELETE FROM `item_sparse` WHERE `ID`=198981;
DROP TEMPORARY TABLE IF EXISTS `tmp_item_sparse_proto`;
CREATE TEMPORARY TABLE `tmp_item_sparse_proto` AS SELECT * FROM `item_sparse` WHERE `ID`=265695;
UPDATE `tmp_item_sparse_proto` SET `ID`=198981, `Display`='Sweetsuckle Incense', `Description`='', `Stackable`=20, `MaxCount`=20,
 `Flags1`=67648, `Flags2`=8192, `Bonding`=4, `OverallQualityID`=1, `ExpansionID`=9, `VerifiedBuild`=69497;
INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;
DROP TEMPORARY TABLE `tmp_item_sparse_proto`;

DELETE FROM `hotfix_data` WHERE `Id`=1490101;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(1490101, 1490101, 4030871717, 198981, 1, 69497);
