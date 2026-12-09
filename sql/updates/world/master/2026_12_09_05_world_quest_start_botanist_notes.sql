-- A quest started by a questgiver gameobject and turned in at a creature has rows in the matching tables.
DELETE FROM `gameobject_queststarter` WHERE `id` = 428135 AND `quest` = 79686;
INSERT INTO `gameobject_queststarter` (`id`, `quest`) VALUES (428135, 79686);
DELETE FROM `creature_questender` WHERE `id` = 218729 AND `quest` = 79686;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES (218729, 79686);
