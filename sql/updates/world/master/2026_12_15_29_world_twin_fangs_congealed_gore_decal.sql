-- Congealed Gore (1292505, areatrigger 42634): the pool's look is not a spell visual kit. SpellXSpellVisual 517013 ->
-- SpellVisual 181139 attaches kit 263534 to the areatrigger (SpellVisualEvent AreaTriggerStart to AreaTriggerEnd), and
-- that kit has no SpellVisualKitEffect row, so the client draws the pool from the areatrigger's own decal. Retail's
-- DecalPropertiesId for 42634 is not in any source; 82 is the decal sniffed on three hostile ground areatriggers
-- (1532 Executioner's Strike, 29999 Cursed Wax, 32026 Lingering Influence) and stands in for it.
UPDATE `areatrigger_create_properties` SET `DecalPropertiesId` = 82 WHERE `Id` = 42634 AND `IsCustom` = 0;
