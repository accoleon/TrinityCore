-- A quest the guide accepts from an NPC spawned at the step's point needs a creature_queststarter row for that NPC:
-- No Time For Heroes (65957) names only the Wrathion 186681 spawned at (2120, 1944), the camp Wrathion 186274 at the
-- Obsidian Bulwark gives it too, so 186274 gets the row and 186681 keeps its own.
DELETE FROM `creature_queststarter` WHERE `id`=186274 AND `quest`=65957;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES
(186274,65957,0);
