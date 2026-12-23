-- A quest started by a questgiver gameobject and turned in at a creature has rows in the matching tables.

DELETE FROM `creature_questender` WHERE `id`=218729;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(218729, 79686);

DELETE FROM `gameobject_queststarter` WHERE `id`=428135;
INSERT INTO `gameobject_queststarter` (`id`, `quest`) VALUES
(428135, 79686);
