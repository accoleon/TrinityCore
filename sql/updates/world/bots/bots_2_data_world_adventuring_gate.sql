-- Quest 72293 'Adventuring in the Dragon Isles' (Sendrax 193362) is the Adventure Mode quest: retail offers it
-- only to characters on accounts that rewarded 66221 'Moving On'. Its Scouting Map (198386) has no spawn and
-- nothing casts spell 394163, so it can never complete here. Gate its availability behind 66221 so Sendrax
-- offers 'Excuse the Mess' (69911) alone to a bot that has not rewarded 66221.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry`=72293;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(19, 0, 72293, 0, 0, 8, 0, 66221, 0, 0, '', 'Adventuring in the Dragon Isles (Adventure Mode) needs Moving On (66221) rewarded; its Scouting Map is not implemented');
