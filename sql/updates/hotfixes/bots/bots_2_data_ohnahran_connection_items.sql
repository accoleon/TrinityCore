-- Ohn'ahran Plains quest items whose Item.db2 row (class 12, quest) has no ItemSparse.db2 row and no
-- hotfixes.item_sparse row: the core reports "item does not exist" and skips their loot rows. The rows
-- below give them a template as quest items (flags of 191055 Camp Provisions), stack 20, no sale value.
-- Names: the Zygor guide's item names; 198460 from its quest objective text.

DELETE FROM `hotfix_data` WHERE `Id` IN (1484101, 1484102, 1484103, 1484104, 1484105);
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(1484101, 1484101, 2442913102, 191101, 1, 69497),
(1484102, 1484102, 2442913102, 191102, 1, 69497),
(1484103, 1484103, 2442913102, 191103, 1, 69497),
(1484104, 1484104, 2442913102, 191085, 1, 69497),
(1484105, 1484105, 2442913102, 198460, 1, 69497);

DELETE FROM `item_sparse` WHERE `ID` IN (191085, 191101, 191102, 191103, 198460);
INSERT INTO `item_sparse` (`ID`, `Description`, `Display3`, `Display2`, `Display1`, `Display`, `ExpansionID`, `StatModifierBonusStat1`, `StatModifierBonusStat2`, `StatModifierBonusStat3`, `StatModifierBonusStat4`, `StatModifierBonusStat5`, `StatModifierBonusStat6`, `StatModifierBonusStat7`, `StatModifierBonusStat8`, `StatModifierBonusStat9`, `StatModifierBonusStat10`, `Stackable`, `MaxCount`, `AllowableRace1`, `AllowableRace2`, `VendorStackCount`, `PriceVariance`, `PriceRandomValue`, `Flags1`, `Flags2`, `ItemSquishEraID`, `ItemLevel`, `AllowableClass`, `Bonding`, `RequiredLevel`, `OverallQualityID`, `VerifiedBuild`) VALUES
(191085, '', '', '', '', 'Perfectly Tender Turtle Meat', 9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 20, 20, -1, -1, 1, 1, 1.0014, 67648, 8192, 2, 1, -1, 4, 1, 1, 69497),
(191101, '', '', '', '', 'River Reeds', 9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 20, 20, -1, -1, 1, 1, 1.0014, 67648, 8192, 2, 1, -1, 4, 1, 1, 69497),
(191102, '', '', '', '', 'Fowl Tailfeathers', 9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 20, 20, -1, -1, 1, 1, 1.0014, 67648, 8192, 2, 1, -1, 4, 1, 1, 69497),
(191103, '', '', '', '', 'Salamanther Heart', 9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 20, 20, -1, -1, 1, 1, 1.0014, 67648, 8192, 2, 1, -1, 4, 1, 1, 69497),
(198460, '', '', '', '', 'Flyspawn Beetle Parts', 9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 20, 20, -1, -1, 1, 1, 1.0014, 67648, 8192, 2, 1, -1, 4, 1, 1, 69497);
