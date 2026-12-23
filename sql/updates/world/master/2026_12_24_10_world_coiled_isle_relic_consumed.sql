-- Ossified Relic: a looted relic despawns until its respawn. The chest flag Consumable (1) is Data20; Data3 is unused, and without
-- the flag the chest is ready again at once with new loot.
UPDATE `gameobject_template` SET `Data3` = 0, `Data20` = 1 WHERE `entry` IN (652482,653064,673863);
