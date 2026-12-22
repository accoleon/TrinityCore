-- The gather capacity lane walks the interruptible casts of a creature one by one (BotGatherCasts.h), so its rates hold none of their
-- damage. Earthwhisper Tender 241814: the seed's damage on the other members is Earth Bolt 1241214's. The rows learned of the
-- creatures that repeat interruptible casts hold that damage: they are learned again from the seeds.
UPDATE `bot_gather_incoming` SET `other_dps`=0 WHERE `entry`=241814 AND `source`<>'learned';
DELETE FROM `bot_gather_incoming` WHERE `source`='learned' AND `entry` IN (241814,241872,245139);
