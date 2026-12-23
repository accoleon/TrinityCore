-- Ossified Relic: a looted relic despawns until its respawn. The chest flag Consumable (1) is Data20; Data3 is unused, and without
-- the flag the chest is ready again at once with new loot.

DELETE FROM `gameobject_template` WHERE `entry` IN (652482, 653064, 673863);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `Data0`, `Data1`, `Data20`, `ScriptName`) VALUES
(652482, 3, 39278, 'Ossified Relic', 43, 653064, 1, 'go_coiled_isle_ossified_relic'),
(653064, 3, 39278, 'Ossified Relic', 43, 653064, 1, 'go_coiled_isle_ossified_relic'),
(673863, 3, 39278, 'Ossified Relic', 43, 653064, 1, 'go_coiled_isle_ossified_relic');
