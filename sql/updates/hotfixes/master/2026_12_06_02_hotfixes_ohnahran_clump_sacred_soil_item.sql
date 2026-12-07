-- Clump of Sacred Soil (193257), the Reagents of De-Necromancy (66655) quest item: Item.db2 has a row (class 12, quest)
-- but no ItemSparse.db2 row and no hotfixes.item_sparse row, so the core skips its gameobject_loot_template row
-- ("item does not exist"). The row below gives it a template as a quest item (flags of the other Ohn'ahran Plains quest
-- items), stack 20, no sale value. Name: the quest objective's.
DELETE FROM `item_sparse` WHERE `ID`=193257;
DROP TEMPORARY TABLE IF EXISTS `tmp_item_sparse_proto`;
CREATE TEMPORARY TABLE `tmp_item_sparse_proto` AS SELECT * FROM `item_sparse` WHERE `ID`=265695;
UPDATE `tmp_item_sparse_proto` SET `ID`=193257, `Display`='Clump of Sacred Soil', `Description`='', `Stackable`=20, `MaxCount`=20,
 `Flags1`=67648, `Flags2`=8192, `Bonding`=4, `OverallQualityID`=1, `ExpansionID`=9, `VerifiedBuild`=69497;
INSERT INTO `item_sparse` SELECT * FROM `tmp_item_sparse_proto`;
DROP TEMPORARY TABLE `tmp_item_sparse_proto`;

DELETE FROM `hotfix_data` WHERE `Id`=1501001;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(1501001, 1501001, 2442913102, 193257, 1, 69497);
