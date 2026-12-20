-- DamageModifier = reference unmitigated melee swing at +2 / our raw swing at DamageModifier 1 (derive-damage-modifier.py,
-- docs/evidence/i1903p; reference report Rq8vjW6TXLaMwYPA +24, level multiplier ratio 6.52, Fortified 1.20 trash / Tyrannical 1.15 boss).
-- entry | creature | DamageModifier | source
-- 241808 | Territorial Matriarch | 1.71 | own
-- 241809 | Curious Yearling | 1.43 | own
-- 241812 | The Hoardmonger | 12.1 | own
-- 241813 | Thornclaw Gatherer | 2.67 | own
-- 241814 | Earthwhisper Tender | 2.73 | own
-- 241816 | Keen-Eyed Striker | 2.69 | own
-- 241869 | Avatar of Determination | 3.26 | own
-- 241872 | Frigid Mauler | 3.63 | own
-- 241874 | Frostfang | 1.81 | own
-- 241876 | Glacial Revenant | 2.77 | own
-- 241911 | Terra Rumbler | 2.73 | own
-- 244100 | Sentinel of Winter | 3.17 | own
-- 244889 | Loa Speaker Nanea | 2.68 | family
-- 245139 | Stormbound Mystic | 2.28 | own
-- 245143 | Ruthless Totemcaller | 1.42 | own
-- 245145 | Bonded Beasttamer | 2.68 | family
-- 245146 | Grizzled Warbringer | 3.08 | own
-- 245190 | Loyal Saberfang | 2.49 | own
-- 245752 | Keen-Eyed Striker | 2.69 | own
-- 245855 | Spirit of Hunger | 4.63 | own
-- 246404 | Nalorakk | 7.43 | own
-- Rows exist only for DifficultyID 0 (Normal/Heroic/Mythic and the keystone fall back to it), so the value is set there.
UPDATE `creature_template` SET `BaseAttackTime`=1000 WHERE `entry`=241812;
UPDATE `creature_template` SET `BaseAttackTime`=4000 WHERE `entry`=241869;
UPDATE `creature_template` SET `BaseAttackTime`=4000 WHERE `entry`=244100;
UPDATE `creature_template_difficulty` SET `DamageModifier`=1.71 WHERE `Entry`=241808 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=1.43 WHERE `Entry`=241809 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=12.1 WHERE `Entry`=241812 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.67 WHERE `Entry`=241813 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.73 WHERE `Entry`=241814 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.69 WHERE `Entry`=241816 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=3.26 WHERE `Entry`=241869 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=3.63 WHERE `Entry`=241872 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=1.81 WHERE `Entry`=241874 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.77 WHERE `Entry`=241876 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.73 WHERE `Entry`=241911 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=3.17 WHERE `Entry`=244100 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.68 WHERE `Entry`=244889 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.28 WHERE `Entry`=245139 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=1.42 WHERE `Entry`=245143 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.68 WHERE `Entry`=245145 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=3.08 WHERE `Entry`=245146 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.49 WHERE `Entry`=245190 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.69 WHERE `Entry`=245752 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=4.63 WHERE `Entry`=245855 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `DamageModifier`=7.43 WHERE `Entry`=246404 AND `DifficultyID`=0;
