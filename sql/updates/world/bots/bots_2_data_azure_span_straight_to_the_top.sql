-- The Azure Span, Straight to the Top 65852 (Kalecgos 185622): search the Bag of Helpful Goods 191978 for the Arcane
-- Stepping Stone 191979 (objective 427066), then use an arcane focus point to reach the top of the Azure Archives
-- (objective 427067, areatrigger 25812 "Azure Archives apex reached"; SEQUENCED after the stone).
-- * Searching Through Bag 371831 requires spell focus 2154, the Arcane Field 376719 (spell focus, radius 8), which had
-- no spawn: both LoreWalker spawns are ported, one beside the Arcane Distortation at the archives' foot.
-- * The Arcane Field carries a player holding the stone up to the apex (go_azure_span_arcane_field); areatrigger 25812
-- stands on the apex floor beside Kalecgos 186184, where the lift lands, instead of at the field.

DELETE FROM `gameobject` WHERE `guid` IN (99475200, 99475201);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99475200, 376719, 2444, 13646, 13825, -5301.67, 1185.52, 749.342, 1, 7200, 255, 1),
(99475201, 376719, 2444, 13646, 13825, -5391.13, 1327.74, 765.821, 1, 7200, 255, 1);

UPDATE `gameobject_template` SET `ScriptName`='go_azure_span_arcane_field' WHERE `entry`=376719;
