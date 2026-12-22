-- Den of Nalorakk: melee swing sizes and armor-ignoring spells as in the retail Mythic+ logs (docs/evidence/i1903ee).
-- A retail swing is CreatureAutoAttackDps x swing time x a modifier (1.5, 2, 2.5, 3, 3.5, 4, 5, 7 or 8) within 2.5%. The core's
-- average roll is 1.25 x CreatureAutoAttackDps (CreatureMeleeRoll::MEAN), so DamageModifier = the retail modifier / 1.25.
-- Mythic (23) and Mythic Keystone (8) rows only, as the rows they replace.
UPDATE `creature_template_difficulty` SET `DamageModifier`=4.0 WHERE `Entry`=241808 AND `DifficultyID` IN (8,23); -- Territorial Matriarch, 5
UPDATE `creature_template_difficulty` SET `DamageModifier`=1.2 WHERE `Entry`=241809 AND `DifficultyID` IN (8,23); -- Curious Yearling, 1.5
UPDATE `creature_template_difficulty` SET `DamageModifier`=5.6 WHERE `Entry`=241812 AND `DifficultyID` IN (8,23); -- The Hoardmonger, main hand 7
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.4 WHERE `Entry` IN (241813,241814,241816,245752) AND `DifficultyID` IN (8,23); -- Thornclaw Gatherer, Earthwhisper Tender, Keen-Eyed Striker, 3
UPDATE `creature_template_difficulty` SET `DamageModifier`=5.6 WHERE `Entry` IN (241869,244100) AND `DifficultyID` IN (8,23); -- Avatar of Determination, Sentinel of Winter, 7
UPDATE `creature_template_difficulty` SET `DamageModifier`=3.2 WHERE `Entry`=241872 AND `DifficultyID` IN (8,23); -- Frigid Mauler, 4
UPDATE `creature_template_difficulty` SET `DamageModifier`=1.6 WHERE `Entry`=241874 AND `DifficultyID` IN (8,23); -- Frostfang, 2
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.4 WHERE `Entry` IN (241876,241911,245190) AND `DifficultyID` IN (8,23); -- Glacial Revenant, Terra Rumbler, Loyal Saberfang, 3
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.4 WHERE `Entry`=245143 AND `DifficultyID` IN (8,23); -- Ruthless Totemcaller, main hand 3
UPDATE `creature_template_difficulty` SET `DamageModifier`=4.0 WHERE `Entry` IN (244889,245855) AND `DifficultyID` IN (8,23); -- Loa Speaker Nanea, Spirit of Hunger, 5
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.0 WHERE `Entry` IN (245139,245148) AND `DifficultyID` IN (8,23); -- Stormbound Mystic, the Grizzled Warbringer's rider, 2.5
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.8 WHERE `Entry`=245146 AND `DifficultyID` IN (8,23); -- Grizzled Warbringer, 3.5
UPDATE `creature_template_difficulty` SET `DamageModifier`=6.4 WHERE `Entry`=246404 AND `DifficultyID` IN (8,23); -- Nalorakk, 8

-- The Hoardmonger swings both weapons, each every 2 s, the off hand half the main hand: a full and a half swing in turn.
UPDATE `creature_template` SET `BaseAttackTime`=2000, `flags_extra`=`flags_extra`|0x800 WHERE `entry`=241812;
-- The two weapons apply to every difficulty. Normal and Heroic read the DifficultyID 0 row and have no logged swing to size them
-- with: their melee damage per second is that of one weapon at DamageModifier 1, so 1 / 1.5 with the off hand's half.
UPDATE `creature_template_difficulty` SET `DamageModifier`=0.6667 WHERE `Entry`=241812 AND `DifficultyID`=0;

-- Bonespiked 1235405 and Primal Echo 1246957 are physical and are not reduced by armor.
DELETE FROM `spell_custom_attr` WHERE `entry` IN (1235405,1246957);
INSERT INTO `spell_custom_attr` (`entry`,`attributes`) VALUES
(1235405,0x00008000),
(1246957,0x00008000);
