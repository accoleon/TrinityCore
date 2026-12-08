-- Lightning Strike: the CreatureDifficulty row's flags (NoXP, NoLoot, ImmunePC, ImmuneNPC, Uninteractible; No Name Plate;
-- Client Local Creature) and the unit flags they stand for, so the hanging lightning visual is no target
UPDATE `creature_template_difficulty` SET `StaticFlags1`=0x266, `StaticFlags3`=0x2000, `StaticFlags5`=0x1000000 WHERE `Entry`=192958;
UPDATE `creature_template` SET `unit_flags`=`unit_flags`|0x02000300 WHERE `entry`=192958;
