-- Echoes of the Fallen: Brena's Totem, when summoned, makes its summoner summon the spirit of each tuskarr corpse within 15 yd and
-- pulses Contact Spirit (it reaches only units of the totem's creator, so the summoned spirits); a summoned spirit
-- speaks its line and credits its summoner once (the per-spirit hidden objective guards the shared count).
-- The two cave-mouth corpses carry each other's entry (wowhead and the guide place Popoak at the first, Lutokk at the second)
-- The corpse look moves from the entry to the corpse spawns, so a summoned spirit stands
-- Contact Spirit reaches the five spirit entries; a Summon Tuskarr spell reaches only the caster's own summons, so it
-- lands at the caster's Brena's Totem; a spirit credits only a summoner whose own spirit objective is still 0

DELETE FROM `conditions` WHERE `SourceGroup`=1 AND (`SourceTypeOrReferenceId`, `SourceEntry`) IN ((13, 371592), (13, 371673), (13, 371743), (13, 371744), (13, 371745), (13, 371746), (22, 186197), (22, 188853), (22, 188854), (22, 188855), (22, 188856));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 1, 371592, 0, 0, 31, 0, 3, 186197, 0, '', 'Contact Spirit - Popoak'),
(13, 1, 371592, 0, 1, 31, 0, 3, 188853, 0, '', 'Contact Spirit - Lutokk'),
(13, 1, 371592, 0, 2, 31, 0, 3, 188854, 0, '', 'Contact Spirit - Kaqiata'),
(13, 1, 371592, 0, 3, 31, 0, 3, 188855, 0, '', 'Contact Spirit - Tuyuki'),
(13, 1, 371592, 0, 4, 31, 0, 3, 188856, 0, '', 'Contact Spirit - Nomurok'),
(13, 1, 371673, 0, 0, 31, 0, 3, 188820, 0, '', 'Summon Tuskarr 1 - at the caster\'s own Brena\'s Totem'),
(13, 1, 371743, 0, 0, 31, 0, 3, 188820, 0, '', 'Summon Tuskarr 2 - at the caster\'s own Brena\'s Totem'),
(13, 1, 371744, 0, 0, 31, 0, 3, 188820, 0, '', 'Summon Tuskarr 3 - at the caster\'s own Brena\'s Totem'),
(13, 1, 371745, 0, 0, 31, 0, 3, 188820, 0, '', 'Summon Tuskarr 4 - at the caster\'s own Brena\'s Totem'),
(13, 1, 371746, 0, 0, 31, 0, 3, 188820, 0, '', 'Summon Tuskarr 5 - at the caster\'s own Brena\'s Totem'),
(22, 1, 186197, 0, 0, 48, 0, 427023, 0, 0, '', 'Popoak - summoner has not contacted Popoak'),
(22, 1, 188853, 0, 0, 48, 0, 427045, 0, 0, '', 'Lutokk - summoner has not contacted Lutokk'),
(22, 1, 188854, 0, 0, 48, 0, 427046, 0, 0, '', 'Kaqiata - summoner has not contacted Kaqiata'),
(22, 1, 188855, 0, 0, 48, 0, 427047, 0, 0, '', 'Tuyuki - summoner has not contacted Tuyuki'),
(22, 1, 188856, 0, 0, 48, 0, 427048, 0, 0, '', 'Nomurok - summoner has not contacted Nomurok');

DELETE FROM `creature_addon` WHERE `guid` IN (9001114, 9001115, 9001116, 9001117);
INSERT INTO `creature_addon` (`guid`, `VisFlags`, `auras`) VALUES
(9001114, 4, '130966'),
(9001115, 4, '130966'),
(9001116, 4, '130966'),
(9001117, 4, '130966');

UPDATE `creature_template` SET `npcflag`=3, `unit_flags`=0, `AIName`='SmartAI' WHERE `entry`=186197;
UPDATE `creature_template` SET `faction`=35, `AIName`='SmartAI' WHERE `entry`=188820;
UPDATE `creature_template` SET `unit_flags`=0, `AIName`='SmartAI' WHERE `entry` IN (188853, 188854, 188855, 188856);

UPDATE `creature_template_addon` SET `VisFlags`=0, `auras`='' WHERE `entry` IN (188853, 188854, 188855, 188856);

DELETE FROM `creature_text` WHERE `CreatureID` IN (186197, 188853, 188854, 188855, 188856);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `Sound`, `BroadcastTextId`, `comment`) VALUES
(186197, 0, 0, 'If that decayed ancient reaches Iskaara, all of our spears and nets won\'t be enough to stop it. You must help us!', 12, 100, 207268, 217755, 'Popoak - spirit contacted'),
(188853, 0, 0, 'We were traveling on the road when the gnolls ambushed us. Take the strength of my spirit to drive them back!', 12, 100, 207266, 217746, 'Lutokk - spirit contacted'),
(188854, 0, 0, 'Please, tell my son Rowie in Iskaara that I love him. And I\'m sorry.', 12, 100, 203620, 217753, 'Kaqiata - spirit contacted'),
(188855, 0, 0, 'I give you my strength, adventurer. Avenge us!', 12, 100, 207271, 217754, 'Tuyuki - spirit contacted'),
(188856, 0, 0, 'Please, don\'t let this decay spread to Iskaara. It will consume and destroy everything we hold dear.', 12, 100, 207267, 217749, 'Nomurok - spirit contacted');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (186197, 188820, 188853, 188854, 188855, 188856);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(186197, 0, 0, 1, 54, 0, 0, 1, 0, 0, 0, 7, 0, 0, 'Popoak - Just summoned - Say line to summoner'),
(186197, 0, 1, 2, 61, 0, 0, 86, 371645, 2, 7, 7, 0, 0, 'Popoak - Linked - Summoner casts Award Kill Credit'),
(186197, 0, 2, 0, 61, 0, 0, 33, 186197, 0, 0, 7, 0, 0, 'Popoak - Linked - Summoner: kill credit Popoak'),
(188820, 0, 0, 0, 60, 5000, 5000, 11, 371592, 2, 0, 1, 0, 0, 'Brena\'s Totem - Update - Cast Contact Spirit'),
(188820, 0, 1, 0, 54, 0, 0, 86, 371673, 2, 7, 19, 186197, 15, 'Brena\'s Totem - Just summoned - Summoner casts Summon Tuskarr 1 at the nearest Popoak within 15 yd'),
(188820, 0, 2, 0, 54, 0, 0, 86, 371743, 2, 7, 19, 188853, 15, 'Brena\'s Totem - Just summoned - Summoner casts Summon Tuskarr 2 at the nearest Lutokk within 15 yd'),
(188820, 0, 3, 0, 54, 0, 0, 86, 371744, 2, 7, 19, 188854, 15, 'Brena\'s Totem - Just summoned - Summoner casts Summon Tuskarr 3 at the nearest Kaqiata within 15 yd'),
(188820, 0, 4, 0, 54, 0, 0, 86, 371745, 2, 7, 19, 188855, 15, 'Brena\'s Totem - Just summoned - Summoner casts Summon Tuskarr 4 at the nearest Tuyuki within 15 yd'),
(188820, 0, 5, 0, 54, 0, 0, 86, 371746, 2, 7, 19, 188856, 15, 'Brena\'s Totem - Just summoned - Summoner casts Summon Tuskarr 5 at the nearest Nomurok within 15 yd'),
(188853, 0, 0, 1, 54, 0, 0, 1, 0, 0, 0, 7, 0, 0, 'Lutokk - Just summoned - Say line to summoner'),
(188853, 0, 1, 2, 61, 0, 0, 86, 371645, 2, 7, 7, 0, 0, 'Lutokk - Linked - Summoner casts Award Kill Credit'),
(188853, 0, 2, 0, 61, 0, 0, 33, 188853, 0, 0, 7, 0, 0, 'Lutokk - Linked - Summoner: kill credit Lutokk'),
(188854, 0, 0, 1, 54, 0, 0, 1, 0, 0, 0, 7, 0, 0, 'Kaqiata - Just summoned - Say line to summoner'),
(188854, 0, 1, 2, 61, 0, 0, 86, 371645, 2, 7, 7, 0, 0, 'Kaqiata - Linked - Summoner casts Award Kill Credit'),
(188854, 0, 2, 0, 61, 0, 0, 33, 188854, 0, 0, 7, 0, 0, 'Kaqiata - Linked - Summoner: kill credit Kaqiata'),
(188855, 0, 0, 1, 54, 0, 0, 1, 0, 0, 0, 7, 0, 0, 'Tuyuki - Just summoned - Say line to summoner'),
(188855, 0, 1, 2, 61, 0, 0, 86, 371645, 2, 7, 7, 0, 0, 'Tuyuki - Linked - Summoner casts Award Kill Credit'),
(188855, 0, 2, 0, 61, 0, 0, 33, 188855, 0, 0, 7, 0, 0, 'Tuyuki - Linked - Summoner: kill credit Tuyuki'),
(188856, 0, 0, 1, 54, 0, 0, 1, 0, 0, 0, 7, 0, 0, 'Nomurok - Just summoned - Say line to summoner'),
(188856, 0, 1, 2, 61, 0, 0, 86, 371645, 2, 7, 7, 0, 0, 'Nomurok - Linked - Summoner casts Award Kill Credit'),
(188856, 0, 2, 0, 61, 0, 0, 33, 188856, 0, 0, 7, 0, 0, 'Nomurok - Linked - Summoner: kill credit Nomurok');
