-- A trapped animal opens its gossip, takes one Duskpaw Key from the player, gives the Freed Animal Kill Credit and despawns.

UPDATE `creature_template` SET `npcflag` = 3, `AIName` = 'SmartAI' WHERE `entry` IN (187573,187574,187575,187578,187579,187580);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceEntry` IN (187573,187574,187575,187578,187579,187580);
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (187573,187574,187575,187578,187579,187580);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(187573, 0, 0, 1, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 187805, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Mammoth - On gossip hello - Give kill credit to the player'),
(187573, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 57, 191736, 1, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Mammoth - On link - Remove one Duskpaw Key from the player'),
(187573, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Mammoth - On link - Close gossip'),
(187573, 0, 3, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 1, 100, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Mammoth - On link - Despawn'),
(187574, 0, 0, 1, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 187805, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Hornswog - On gossip hello - Give kill credit to the player'),
(187574, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 57, 191736, 1, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Hornswog - On link - Remove one Duskpaw Key from the player'),
(187574, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Hornswog - On link - Close gossip'),
(187574, 0, 3, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 1, 100, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Hornswog - On link - Despawn'),
(187575, 0, 0, 1, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 187805, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Vorquin - On gossip hello - Give kill credit to the player'),
(187575, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 57, 191736, 1, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Vorquin - On link - Remove one Duskpaw Key from the player'),
(187575, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Vorquin - On link - Close gossip'),
(187575, 0, 3, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 1, 100, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Vorquin - On link - Despawn'),
(187578, 0, 0, 1, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 187805, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Bruffalon - On gossip hello - Give kill credit to the player'),
(187578, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 57, 191736, 1, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Bruffalon - On link - Remove one Duskpaw Key from the player'),
(187578, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Bruffalon - On link - Close gossip'),
(187578, 0, 3, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 1, 100, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Bruffalon - On link - Despawn'),
(187579, 0, 0, 1, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 187805, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Beaver - On gossip hello - Give kill credit to the player'),
(187579, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 57, 191736, 1, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Beaver - On link - Remove one Duskpaw Key from the player'),
(187579, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Beaver - On link - Close gossip'),
(187579, 0, 3, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 1, 100, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Beaver - On link - Despawn'),
(187580, 0, 0, 1, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 187805, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Ottuk - On gossip hello - Give kill credit to the player'),
(187580, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 57, 191736, 1, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Ottuk - On link - Remove one Duskpaw Key from the player'),
(187580, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Ottuk - On link - Close gossip'),
(187580, 0, 3, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 1, 100, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Trapped Ottuk - On link - Despawn');
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 1, 187573, 0, 0, 2, 0, 191736, 1, 0, '', 0, 0, 0, '', 'Trapped Mammoth gossip hello: the player holds a Duskpaw Key'),
(22, 1, 187574, 0, 0, 2, 0, 191736, 1, 0, '', 0, 0, 0, '', 'Trapped Hornswog gossip hello: the player holds a Duskpaw Key'),
(22, 1, 187575, 0, 0, 2, 0, 191736, 1, 0, '', 0, 0, 0, '', 'Trapped Vorquin gossip hello: the player holds a Duskpaw Key'),
(22, 1, 187578, 0, 0, 2, 0, 191736, 1, 0, '', 0, 0, 0, '', 'Trapped Bruffalon gossip hello: the player holds a Duskpaw Key'),
(22, 1, 187579, 0, 0, 2, 0, 191736, 1, 0, '', 0, 0, 0, '', 'Trapped Beaver gossip hello: the player holds a Duskpaw Key'),
(22, 1, 187580, 0, 0, 2, 0, 191736, 1, 0, '', 0, 0, 0, '', 'Trapped Ottuk gossip hello: the player holds a Duskpaw Key');
