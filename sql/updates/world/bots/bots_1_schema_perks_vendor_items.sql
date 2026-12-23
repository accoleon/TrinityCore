CREATE TABLE IF NOT EXISTS `perks_vendor_items` (
  `VendorItemID` int NOT NULL COMMENT 'Unique vendor item ID in the perks system',
  `MountID` int NOT NULL DEFAULT '0' COMMENT 'Mount ID (0 if not a mount)',
  `BattlePetSpeciesID` int NOT NULL DEFAULT '0' COMMENT 'Battle pet species ID (0 if N/A)',
  `TransmogSetID` int NOT NULL DEFAULT '0' COMMENT 'Transmog set ID (0 if N/A)',
  `ItemModifiedAppearanceID` int NOT NULL DEFAULT '0' COMMENT 'Item modified appearance ID (0 if N/A)',
  `TransmogIllusionID` int NOT NULL DEFAULT '0' COMMENT 'Transmog illusion ID (0 if N/A)',
  `ToyID` int NOT NULL DEFAULT '0' COMMENT 'Toy ID (0 if N/A)',
  `WarbandSceneID` int NOT NULL DEFAULT '0' COMMENT 'Warband scene ID (0 if N/A)',
  `Price` int NOT NULL DEFAULT '0' COMMENT 'Cost in Traders Tender',
  `OriginalPrice` int NOT NULL DEFAULT '0' COMMENT 'Pre-discount price (0 = no discount)',
  `AvailableUntil` int unsigned NOT NULL DEFAULT '0' COMMENT 'Unix timestamp expiry',
  `Disabled` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1 = item disabled',
  `DoesNotExpire` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1 = permanent item',
  PRIMARY KEY (`VendorItemID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Perks Program vendor item definitions';
