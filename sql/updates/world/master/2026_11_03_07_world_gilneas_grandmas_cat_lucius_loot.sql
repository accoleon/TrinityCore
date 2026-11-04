-- 14401 "Grandma's Cat" asks for Chance the Cat 49281, which nothing dropped: Lucius the Cruel 36461,
-- who grabs the cat, drops it (LoA-Pandaria v1.0.4 creature_loot_template 36461: 49281, quest drop 100%).
UPDATE `creature_template_difficulty` SET `LootID`=36461 WHERE `Entry`=36461 AND `DifficultyID` IN (0,1);
DELETE FROM `creature_loot_template` WHERE `Entry`=36461 AND `ItemType`=0 AND `Item`=49281;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(36461,0,49281,100,1,1,0,1,1,'Lucius the Cruel - Chance the Cat (14401)');

-- LoA summons Lucius per player when the cat is picked up; the static spawn here comes back for the next
-- player in 60 s instead of 7200 s (derived: the Forsaken Invader respawn LoA uses in the same phase).
UPDATE `creature` SET `spawntimesecs`=60 WHERE `id`=36461 AND `map`=654;
