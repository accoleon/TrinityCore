-- single Alleria. Follower 130919 (summoned per player by the upstream conversation) is the 48962 giver again;

DELETE FROM `creature_queststarter` WHERE `id`=130919;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(130919, 48962);
