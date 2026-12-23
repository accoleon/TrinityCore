-- Silvermoon City portal trainers teach their portal/teleport spells.
-- 239673 Magistrix Narinth <Portal Trainer> (spawn 11800210, areaId 16079) and
-- 261304 Archmage Celindra <Portal Trainer> (spawn 11800212, areaId 16082) are spawned and live;
-- this adds the missing trainer service. Spells mirror the shipped counterparts
-- 16654 Narinth (trainer 35) and 29156 Celindra (trainer 114), plus the two new Silvermoon spells.
-- trainer rows: source = shipped TDB trainers 35/114 (Greeting 'Welcome!', Type 0).
-- Magistrix Narinth <Portal Trainer> 239673
-- Archmage Celindra <Portal Trainer> 261304
-- trainer_spell rows: source = shipped trainer 35 minus 224871 (Portal: Dalaran - Broken Isles)
-- plus 1259194 (Portal: Silvermoon City) and 1259190 (Teleport: Silvermoon City), MoneyCost 168000.
-- creature_trainer rows: source = shipped 16654 (menu 4824, option 0) and 29156 (menu 9777, option 0).
-- gossip_menu_option rows: source = shipped menus 4824/9777 (OptionNpc 3 Trainer, broadcast text 8442,
-- GossipOptionID = -(MenuID*100 + OptionID)). OptionID 1 of menu 38477 (the flavour line) is left untouched.
-- npcflag 17 = UNIT_NPC_FLAG_GOSSIP (1) | UNIT_NPC_FLAG_TRAINER (0x10), the end state.

UPDATE `creature_template` SET `faction`=35, `npcflag`=17 WHERE `entry` IN (239673, 261304);

DELETE FROM `creature_trainer` WHERE `CreatureID` IN (239673, 261304);
INSERT INTO `creature_trainer` (`CreatureID`, `TrainerID`, `MenuID`, `OptionID`) VALUES
(239673, 900001, 38477, 0),
(261304, 900002, 42681, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=42681;
DELETE FROM `gossip_menu_option` WHERE `MenuID`=38477 AND `OptionID`=0;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `VerifiedBuild`) VALUES
(38477, -3847700, 0, 3, 'Please teach me.', 8442, 69497),
(42681, -4268100, 0, 3, 'Please teach me.', 8442, 69497);

DELETE FROM `trainer` WHERE `Id` IN (900001, 900002);
INSERT INTO `trainer` (`Id`, `Type`, `Greeting`, `VerifiedBuild`) VALUES
(900001, 0, 'Welcome!', 69497),
(900002, 0, 'Welcome!', 69497);

DELETE FROM `trainer_spell` WHERE `TrainerId` IN (900001, 900002);
INSERT INTO `trainer_spell` (`TrainerId`, `SpellId`, `MoneyCost`, `ReqLevel`, `VerifiedBuild`) VALUES
(900001, 3563, 5100, 0, 69497),
(900001, 3566, 5100, 0, 69497),
(900001, 3567, 5100, 0, 69497),
(900001, 11417, 16500, 0, 69497),
(900001, 11418, 16500, 0, 69497),
(900001, 11420, 16500, 0, 69497),
(900001, 32267, 16500, 0, 69497),
(900001, 32272, 5100, 0, 69497),
(900001, 35715, 81000, 21, 69497),
(900001, 35717, 105000, 24, 69497),
(900001, 49358, 22500, 0, 69497),
(900001, 49361, 22500, 0, 69497),
(900001, 53140, 150000, 21, 69497),
(900001, 53142, 168000, 24, 69497),
(900001, 88344, 282000, 21, 69497),
(900001, 88346, 282000, 24, 69497),
(900001, 132626, 423000, 24, 69497),
(900001, 132627, 423000, 21, 69497),
(900001, 176242, 635000, 21, 69497),
(900001, 176244, 635000, 24, 69497),
(900001, 224869, 500000, 21, 69497),
(900001, 281402, 750000, 24, 69497),
(900001, 281404, 750000, 21, 69497),
(900001, 344587, 168000, 52, 69497),
(900001, 344597, 168000, 58, 69497),
(900001, 1259190, 168000, 80, 69497),
(900001, 1259194, 168000, 68, 69497),
(900002, 1259190, 168000, 80, 69497),
(900002, 1259194, 168000, 68, 69497);
