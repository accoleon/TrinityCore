INSERT IGNORE INTO creature SELECT * FROM gz_removed_creature;
DROP TABLE gz_removed_creature;
INSERT IGNORE INTO creature_formations SELECT * FROM gz_removed_creature_formations;
DROP TABLE gz_removed_creature_formations;
INSERT IGNORE INTO creature_addon SELECT * FROM gz_removed_creature_addon;
DROP TABLE gz_removed_creature_addon;
