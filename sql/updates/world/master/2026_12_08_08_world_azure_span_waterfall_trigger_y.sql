-- The first waterfall credit areatrigger of the Water Safety quest carries a negated Y; its seven siblings are at
-- positive Y, as is the guide's point for it.
UPDATE `areatrigger` SET `PosY` = 3382 WHERE `SpawnId` = 99451033 AND `PosY` = -3382;
