-- Quest 65802 (Supplies for the Journey) collects item 191055 (Camp Provisions) and 192812 (Feralbloom Pod). Item.db2
-- holds both as quest-class items, ItemSparse.db2 holds neither and hotfixes.item_sparse has no row, so the core
-- reports "item does not exist" and skips their loot rows. The rows below give them a template: quest items
-- (flags as Oathstone Fragment 191131), stack 20, no sale value. 191055 already has its hotfix_data row.

DELETE FROM `hotfix_data` WHERE `Id`=1325710;
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(1325710, 1325710, 2442913102, 192812, 1, 69497);

DELETE FROM `item_sparse` WHERE `ID` IN (191055, 192812);
INSERT INTO `item_sparse` (`ID`, `Description`, `Display3`, `Display2`, `Display1`, `Display`, `ExpansionID`, `StatModifierBonusStat1`, `StatModifierBonusStat2`, `StatModifierBonusStat3`, `StatModifierBonusStat4`, `StatModifierBonusStat5`, `StatModifierBonusStat6`, `StatModifierBonusStat7`, `StatModifierBonusStat8`, `StatModifierBonusStat9`, `StatModifierBonusStat10`, `Stackable`, `MaxCount`, `AllowableRace1`, `AllowableRace2`, `VendorStackCount`, `PriceVariance`, `PriceRandomValue`, `Flags1`, `Flags2`, `ItemSquishEraID`, `ItemLevel`, `AllowableClass`, `Bonding`, `RequiredLevel`, `OverallQualityID`, `VerifiedBuild`) VALUES
(191055, '', '', '', '', 'Camp Provisions', 9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 20, 20, -1, -1, 1, 1, 1.0014, 67648, 8192, 2, 1, -1, 4, 1, 1, 69497),
(192812, '', '', '', '', 'Feralbloom Pod', 9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 20, 20, -1, -1, 1, 1, 1.0014, 67648, 8192, 2, 1, -1, 4, 1, 1, 69497);
