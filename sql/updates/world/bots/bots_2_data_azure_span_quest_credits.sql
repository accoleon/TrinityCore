-- The Azure Span: the talks, corpses, offerings and enemies whose credit no other row gives.
-- Another Ambush (65869): Akiun's option, then the option of each of the four bodies; a body counts once. The gnolls that jump the
-- player at the bodies are not played.
-- Gather the Family (66210): each of the four chests holds its offering; the offering looted counts one collected.
-- One Bad Apple (65595): the gnolls of the first two cages are hostile but wait for the player's attack, the third is talked to.
-- Whack-a-Gnoll (66270): the five warlords stand on the challengers' ground; Doomblood comes when Deathwind falls, and his death fills
-- the bar. Estimates: his place, his coming on that death, and the warlords' return after 90 s.
-- They Took the Kits (70338): the kits are given to Sylvie by her option.
-- Welcome to the Assembly (70550): Venthi 194680 offers it (she ends it too); Xavin's option opens the assembly's traits.
-- Options whose menu the world data lacks carry the guides' option ids and texts.

UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=187730;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (190136, 195637);
UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=189979;
UPDATE `creature_template` SET `faction`=14, `AIName`='SmartAI' WHERE `entry` IN (189953, 189981);
UPDATE `creature_template` SET `faction`=14, `KillCredit1`=187808 WHERE `entry`=187753;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=187750;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2316 WHERE `Entry`=187753 AND `DifficultyID`=0;

DELETE FROM `creature_queststarter` WHERE `id`=194680 AND `quest`=70550;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(194680, 70550);

UPDATE `gameobject_template` SET `Data1`=`entry` WHERE `entry` IN (377472, 377475, 377477, 377478);
DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (377472, 377475, 377477, 377478);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(377472, 0, 194115, 1, 'Stone Sculpture'),
(377475, 0, 194119, 1, 'Ornamented Shield'),
(377477, 0, 194120, 1, 'Decorated Teapot'),
(377478, 0, 194121, 1, 'Handcrafted Boat');

DELETE FROM `quest_template_addon` WHERE `ID` IN (66210, 70550);
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(66210, 'SmartQuest'),
(70550, 'quest_azure_span_welcome_to_the_assembly');

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (190136, 187722, 190142, 190143, 190074, 189979, 193068, 195637);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(190136, 10190136),
(187722, 10190136),
(190142, 10190142),
(190143, 10190143),
(190074, 10190074),
(189979, 28073),
(193068, 10193068),
(195637, 10195637);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10190136, 10190142, 10190143, 10190074, 10193068, 10195637);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10190136, 16777215),
(10190142, 16777215),
(10190143, 16777215),
(10190074, 16777215),
(10193068, 16777215),
(10195637, 16777215);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10190136, 10190142, 10190143, 10190074, 10193068, 10195637);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(10190136, 55691, 0, '<Inspect the corpse further...>', 1),
(10190142, 55692, 0, '<Inspect the corpse further...>', 1),
(10190143, 55693, 0, '<Inspect the corpse further...>', 1),
(10190074, 55694, 0, '<Inspect the corpse further...>', 1),
(10193068, 95272, 0, '<Return the kits to their mother.>', 1),
(10195637, 107115, 0, '<View Cobalt Assembly abilities.>', 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (187722, 187730, 187750, 189953, 189979, 189981, 190074, 190136, 190142, 190143, 193068, 195637);
DELETE FROM `smart_scripts` WHERE `source_type`=5 AND `entryorguid` IN (66210);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(187730, 0, 0, 1, 62, 28049, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Akiun - On option - Close gossip'),
(187730, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 187732, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Akiun - Linked - Credit'),
(190136, 0, 0, 1, 62, 10190136, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Tuskarr Fisherman - On option - Close gossip'),
(190136, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 190137, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Tuskarr Fisherman - Linked - Credit'),
(190136, 0, 2, 0, 61, 0, 0, 0, 0, 0, 33, 187731, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Tuskarr Fisherman - Linked - Credit'),
(187722, 0, 0, 1, 62, 10190136, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Tuskarr Fisherman - On option - Close gossip'),
(187722, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 190137, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Tuskarr Fisherman - Linked - Credit'),
(187722, 0, 2, 0, 61, 0, 0, 0, 0, 0, 33, 187731, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Tuskarr Fisherman - Linked - Credit'),
(190142, 0, 0, 1, 62, 10190142, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Tuskarr Hunter - On option - Close gossip'),
(190142, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 190138, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Tuskarr Hunter - Linked - Credit'),
(190142, 0, 2, 0, 61, 0, 0, 0, 0, 0, 33, 187731, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Tuskarr Hunter - Linked - Credit'),
(190143, 0, 0, 1, 62, 10190143, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Tuskarr Craftsman - On option - Close gossip'),
(190143, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 190139, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Tuskarr Craftsman - Linked - Credit'),
(190143, 0, 2, 0, 61, 0, 0, 0, 0, 0, 33, 187731, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Tuskarr Craftsman - Linked - Credit'),
(190074, 0, 0, 1, 62, 10190074, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Festering Gnoll - On option - Close gossip'),
(190074, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 190140, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Festering Gnoll - Linked - Credit'),
(190074, 0, 2, 0, 61, 0, 0, 0, 0, 0, 33, 187731, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Festering Gnoll - Linked - Credit'),
(66210, 5, 0, 0, 48, 428642, 0, 0, 0, 0, 33, 191822, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Gather the Family - Stone Sculpture looted - Credit an offering collected'),
(66210, 5, 1, 0, 48, 428654, 0, 0, 0, 0, 33, 191822, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Gather the Family - Ornamented Shield looted - Credit an offering collected'),
(66210, 5, 2, 0, 48, 428655, 0, 0, 0, 0, 33, 191822, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Gather the Family - Decorated Teapot looted - Credit an offering collected'),
(66210, 5, 3, 0, 48, 428656, 0, 0, 0, 0, 33, 191822, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Gather the Family - Handcrafted Boat looted - Credit an offering collected'),
(189953, 0, 0, 0, 37, 0, 0, 0, 0, 0, 8, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, '"Friendly" Gnoll - On AI init - Defensive'),
(189981, 0, 0, 0, 37, 0, 0, 0, 0, 0, 8, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, '"Friendly" Gnoll - On AI init - Defensive'),
(189979, 0, 0, 1, 62, 28073, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Friendly Gnoll - On option - Close gossip'),
(189979, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 189979, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Friendly Gnoll - Linked - Credit'),
(187750, 0, 0, 0, 6, 0, 0, 0, 0, 0, 12, 187753, 4, 120000, 0, 0, 0, 8, -3927, 3153, 175.5, 0, 'Deathwind - On death - Summon Doomblood'),
(193068, 0, 200, 201, 62, 10193068, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Sylvie - On option - Close gossip'),
(193068, 0, 201, 0, 61, 0, 0, 0, 0, 0, 33, 195621, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Sylvie - Linked - Credit'),
(195637, 0, 0, 1, 62, 10195637, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Xavin - On option - Close gossip'),
(195637, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 195637, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Xavin - Linked - Credit'),
(193068, 0, 100, 0, 64, 0, 0, 0, 0, 0, 33, 193068, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Sylvie - On gossip hello - Credit'),
(193068, 0, 101, 0, 64, 0, 0, 0, 0, 0, 33, 194025, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Sylvie - On gossip hello - Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=28049 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10190136 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10190142 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10190143 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10190074 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=28073 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10193068 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10195637 AND `SourceEntry`=0 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(15, 28049, 0, 0, 0, 9, 0, 65869, 0, 0, 0, '', 'Akiun - while Another Ambush is taken'),
(15, 28049, 0, 0, 0, 48, 0, 427266, 0, 0, 0, '', 'Akiun - until he has told it'),
(15, 10190136, 0, 0, 0, 48, 0, 427266, 0, 1, 0, '', 'Tuskarr Fisherman - once Akiun has told it'),
(15, 10190136, 0, 0, 0, 48, 0, 427522, 0, 0, 0, '', 'Tuskarr Fisherman - until this body is examined'),
(15, 10190142, 0, 0, 0, 48, 0, 427266, 0, 1, 0, '', 'Tuskarr Hunter - once Akiun has told it'),
(15, 10190142, 0, 0, 0, 48, 0, 427523, 0, 0, 0, '', 'Tuskarr Hunter - until this body is examined'),
(15, 10190143, 0, 0, 0, 48, 0, 427266, 0, 1, 0, '', 'Tuskarr Craftsman - once Akiun has told it'),
(15, 10190143, 0, 0, 0, 48, 0, 427524, 0, 0, 0, '', 'Tuskarr Craftsman - until this body is examined'),
(15, 10190074, 0, 0, 0, 48, 0, 427266, 0, 1, 0, '', 'Festering Gnoll - once Akiun has told it'),
(15, 10190074, 0, 0, 0, 48, 0, 427525, 0, 0, 0, '', 'Festering Gnoll - until this body is examined'),
(15, 28073, 0, 0, 0, 48, 0, 427426, 0, 1, 0, '', 'Friendly Gnoll - once the second cage is opened'),
(15, 28073, 0, 0, 0, 48, 0, 427424, 0, 0, 0, '', 'Friendly Gnoll - until he is consulted'),
(15, 10193068, 0, 0, 0, 48, 0, 430514, 0, 5, 0, '', 'Sylvie - once five kits are rescued'),
(15, 10193068, 0, 0, 0, 48, 0, 430595, 0, 0, 0, '', 'Sylvie - until the kits are returned'),
(15, 10195637, 0, 0, 0, 9, 0, 70550, 0, 0, 0, '', 'Xavin - while Welcome to the Assembly is taken'),
(15, 10195637, 0, 0, 0, 48, 0, 431467, 0, 0, 0, '', 'Xavin - until he is spoken to');
