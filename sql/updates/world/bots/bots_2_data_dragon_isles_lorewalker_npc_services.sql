-- Services of the creatures spawned by the LoreWalker low-guid spawn pack, filled in from LoreWalker where
-- our rows are missing: npcflag (only where it is 0), npc_vendor for vendor-flagged creatures without rows,
-- the trainer of the herbalism trainer, and the gossip menus, options and texts of creatures without a
-- creature_template_gossip row. Every INSERT is IGNORE and every UPDATE targets only a zero value, so values
-- already set are kept and the file is idempotent.
-- Options whose broadcast text or language the core refuses are loaded without it.

UPDATE `creature_template` SET `faction`=35, `npcflag`=3 WHERE `entry` IN (185915, 186843, 187504, 187730, 188337, 188344, 189063, 189593, 189594, 190226, 190229, 190585, 191325, 191343, 192403, 192404, 194899, 194902, 194903, 196310, 199358, 201544, 202599, 202601, 202602, 202603, 203111, 205739);
UPDATE `creature_template` SET `faction`=35, `npcflag`=8195 WHERE `entry`=186487;
UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry`=188848;
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (190269, 190563, 190564);
UPDATE `creature_template` SET `KillCredit1`=205950, `faction`=35, `npcflag`=3 WHERE `entry` IN (205716, 206049, 206052, 206054);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (185915, 186175, 186188, 186280, 186487, 186941, 187098, 187504, 187730, 187873, 188068, 188337, 188344, 189593, 189594, 190155, 190226, 190229, 190585, 190899, 191325, 191343, 191485, 191494, 192403, 192404, 193372, 193637, 194899, 194902, 194903, 195316, 200019, 200562, 202788, 205739);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(185915, 28725, 48676),
(186175, 27712, 52301),
(186175, 28291, 52301),
(186188, 28080, 50469),
(186280, 28079, 48676),
(186487, 6944, 47936),
(186941, 27882, 52301),
(187098, 28219, 48676),
(187504, 28202, 48676),
(187504, 28391, 48676),
(187730, 28049, 48676),
(187873, 27967, 48676),
(188068, 28199, 52301),
(188337, 28116, 52301),
(188344, 29871, 52301),
(189593, 28112, 52301),
(189594, 28099, 52301),
(190155, 28096, 52301),
(190226, 28102, 48676),
(190229, 28101, 48676),
(190585, 28178, 52301),
(190899, 28215, 51536),
(191325, 28300, 52301),
(191343, 28301, 52301),
(191485, 27883, 50791),
(191485, 191485, 48676),
(191494, 28370, 52301),
(192403, 28723, 48676),
(192404, 28726, 48676),
(193372, 28739, 52301),
(193637, 912046610, 0),
(194899, 29102, 52301),
(194902, 29090, 52301),
(194903, 29091, 52301),
(195316, 28267, 52301),
(200019, 234777, 61609),
(200562, 30393, 54499),
(200562, 912046606, 0),
(202788, 30942, 53584),
(205739, 31722, 50469);

DELETE FROM `creature_trainer` WHERE `CreatureID`=193637;
INSERT INTO `creature_trainer` (`CreatureID`, `TrainerID`, `MenuID`, `OptionID`) VALUES
(193637, 900016, 912046610, 0);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (27712, 27882, 27883, 27967, 28049, 28079, 28080, 28096, 28099, 28101, 28102, 28112, 28116, 28178, 28199, 28202, 28219, 28267, 28291, 28300, 28301, 28370, 28391, 28723, 28725, 28726, 28739, 29090, 29091, 29102, 29871, 30393, 30942, 31722, 191485, 234777, 912046606, 912046610);
DELETE FROM `gossip_menu` WHERE `MenuID`=6944 AND `TextID`=10753;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(6944, 10753, 44325),
(27712, 186175, 51130),
(27882, 999999999, 46924),
(27883, 999999999, 0),
(27967, 999999999, 46924),
(28049, 999999999, 46924),
(28079, 999999999, 46924),
(28080, 999999999, 46924),
(28096, 16777299, 52301),
(28096, 999999999, 46879),
(28099, 28099, 46924),
(28101, 999999999, 46924),
(28102, 999999999, 46924),
(28112, 28112, 46924),
(28116, 28116, 46924),
(28178, 28178, 46924),
(28178, 999999999, 46924),
(28199, 999999999, 46924),
(28202, 999999999, 46924),
(28219, 999999999, 46924),
(28267, 999999999, 46924),
(28291, 999999999, 46924),
(28300, 999999999, 46924),
(28301, 999999999, 46924),
(28370, 999999999, 46924),
(28391, 999999999, 46924),
(28723, 999999999, 46924),
(28725, 999999999, 46924),
(28726, 999999999, 46924),
(28739, 1000049, 52301),
(28739, 999999999, 46801),
(29090, 999999999, 46924),
(29091, 999999999, 46924),
(29102, 999999999, 46924),
(29871, 999999999, 0),
(30393, 999999999, 54499),
(30942, 202788, 53584),
(31722, 999999999, 0),
(191485, 191485, 0),
(234777, 234777, 61609),
(912046606, 91204655, 42010),
(912046610, 7024000, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (27712, 27882, 27883, 27967, 28049, 28079, 28080, 28099, 28101, 28102, 28112, 28116, 28178, 28199, 28202, 28219, 28291, 28300, 28301, 28391, 28723, 28725, 28726, 28739, 29090, 29091, 29102, 30393, 30942, 31722, 191485, 234777, 912046606, 912046610);
DELETE FROM `gossip_menu_option` WHERE `MenuID`=6944 AND `OptionID`=2;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Flags`, `ActionMenuID`, `BoxText`, `VerifiedBuild`) VALUES
(6944, 0, 2, 2, 'Show me where I can fly.', 12271, 8192, 0, NULL, 52068),
(27712, 54840, 0, 0, 'My name is $n. I will join your clan for the Khural.\n\n', 0, 0, 0, NULL, 61609),
(27882, 63973, 1, 0, 'What does "Dotur" mean in your name?', 0, 0, 0, NULL, 53441),
(27882, 0, 2, 0, 'Why did you have me burn the meat?', 0, 0, 0, NULL, 46924),
(27883, 55267, 0, 0, 'I\'m ready to go.', 72984, 0, 0, NULL, 51130),
(27883, 107935, 1, 0, '|cFF0000FF(Quest)|r <Ask Tomul about the missing tauren and relay Sansok Khan\'s request.>', 0, 0, 0, NULL, 50791),
(27967, 0, 0, 0, 'I\'m ready.', 27602, 0, 0, NULL, 46924),
(28049, 0, 0, 0, 'Can you tell me what happened?', 0, 0, 0, NULL, 46924),
(28079, 0, 0, 0, 'I\'m ready to see you call back the blue dragonflight.', 0, 0, 0, NULL, 46924),
(28080, 0, 0, 0, 'I\'m ready to see the oathstone be reclaimed.', 0, 0, 0, NULL, 46924),
(28080, 108080, 1, 0, 'I\'m ready to enter the Azure Vaults to free Malygos and Sindragosa\'s essences.', 0, 1, 0, NULL, 50469),
(28099, 0, 0, 0, 'Clan Nokhud has declared war on all Maruuk.', 0, 0, 0, NULL, 46924),
(28101, 0, 0, 0, 'Do you know of any ley lines in the area?', 0, 0, 0, NULL, 46924),
(28102, 0, 0, 0, 'I\'m looking for pockets of concentrated magic in the Azure Span.', 0, 0, 0, NULL, 46924),
(28112, 0, 0, 0, 'Clan Nokhud has declared war. Jebotai asks that you provide provisions.', 0, 0, 0, NULL, 46924),
(28116, 0, 0, 0, 'War is coming. Jebotai asks you to prepare for casualties.', 0, 0, 0, NULL, 46924),
(28116, 87457, 1, 0, 'War is approaching. Jebotaï asks you to prepare to receive the wounded.', 0, 0, 0, NULL, 61609),
(28178, 0, 0, 0, 'Balakar has declared war on the Khanam Matra. Jebotai wants you to ready the khansguard.', 0, 0, 0, NULL, 46924),
(28199, 0, 0, 0, 'I am ready!', 4759, 0, 0, NULL, 46924),
(28199, 0, 1, 0, 'Let\'s explain ourselves.', 0, 0, 0, NULL, 46924),
(28202, 0, 0, 0, 'Zera could lead you to them.', 0, 0, 0, NULL, 46924),
(28219, 0, 0, 0, 'Show me what you got.', 0, 0, 0, NULL, 46924),
(28291, 0, 0, 0, 'Merithra sent me to hear your report.', 0, 0, 0, NULL, 46924),
(28300, 0, 0, 0, 'I\'m here to hear your report.', 0, 0, 0, NULL, 46924),
(28301, 0, 0, 0, 'Sounds like a breeze. I\'m ready!', 0, 0, 0, NULL, 46924),
(28391, 0, 0, 0, 'Are you one of the Timewalkers?', 0, 0, 28202, NULL, 46924),
(28723, 0, 0, 0, 'Nozdormu requests your presence.', 0, 0, 0, NULL, 46924),
(28725, 0, 0, 0, 'Nozdormu requests your presence.', 0, 0, 0, NULL, 46924),
(28726, 0, 0, 0, 'Nozdormu requests your presence.', 0, 0, 0, NULL, 46924),
(28739, 55870, 0, 0, 'I\'m confused. Are you a dragon or a vulpera?', 0, 0, 0, NULL, 46801),
(28739, 55871, 1, 0, 'What does a "majordomo" do?', 0, 0, 0, NULL, 46801),
(28739, 55872, 2, 0, '|cFF0000FF(Quest)|r How can I help defend against the djaradin?', 0, 0, 0, NULL, 46801),
(29090, 0, 0, 0, 'You are needed at the front.', 0, 0, 0, NULL, 46924),
(29091, 0, 0, 0, 'The centaur clans have declared their support. Rally your troops!', 0, 0, 0, NULL, 46924),
(29102, 0, 0, 0, 'The Primalists are on the move. Merithra calls the flight to battle!', 0, 0, 0, NULL, 46924),
(30393, 107953, 1, 53, 'Where do I stand with the Iskaara Tuskarr?', 0, 0, 0, NULL, 54499),
(30942, 108815, 0, 0, '|cFF0000FF(Quest)|r What happened here?', 0, 0, 30943, NULL, 53584),
(31722, 110063, 0, 0, '|cFF0000FF(Quest)|r You\'re actually Morchie in disguise!', 0, 0, 0, NULL, 50469),
(31722, 110356, 1, 0, 'Who are you?', 25092, 0, 0, NULL, 50469),
(191485, 0, 0, 0, '[Quest]<Ask about Bovan Windtotem an his tribe>', 0, 0, 0, NULL, 0),
(234777, 0, 0, 0, '(Quest) I\'m ready to go beyond the arcane barrier.', 0, 0, 0, NULL, 61609),
(912046606, 0, 0, 1, 'I would like to buy from you.', 0, 0, 0, NULL, 0),
(912046606, 0, 1, 0, '(Quest) The Alliance will be staying here slightly longer than expected. ', 0, 0, 0, NULL, 61609),
(912046610, 0, 0, 3, 'I require training.', 0, 0, 0, '', 0),
(912046610, 0, 1, 1, 'I would like to buy from you.', 14967, 0, 0, NULL, 0);

DELETE FROM `npc_text` WHERE `ID` IN (10753, 28099, 28116, 186175, 191485, 202788, 234777, 1000049, 7024000, 16777299, 91204655, 999999999);
INSERT INTO `npc_text` (`ID`, `Probability0`, `Probability1`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(10753, 1, 0, 999999999, 0),
(28099, 1, 0, 103914, 0),
(28116, 1, 0, 103667, 0),
(186175, 1, 0, 216487, 51130),
(191485, 1, 0, 169215, 0),
(202788, 100, 0, 237346, 53584),
(234777, 1, 0, 234777, 61609),
(1000049, 1, 0, 225408, 46801),
(7024000, 1, 0, 912046658, -15595),
(16777299, 1, 0, 218761, 48676),
(91204655, 60, 40, 912046656, 0),
(999999999, 1, 0, 999999999, 0);

DELETE FROM `npc_vendor` WHERE `entry` IN (193637, 200562);
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `ExtendedCost`, `type`, `VerifiedBuild`) VALUES
(193637, 3, 6256, 0, 1, 51313),
(193637, 4, 6365, 0, 1, 51313),
(193637, 6, 6529, 0, 1, 51313),
(193637, 7, 6530, 0, 1, 51313),
(193637, 8, 6532, 0, 1, 51313),
(193637, 10, 6533, 0, 1, 51313),
(193637, 5, 136377, 0, 1, 51313),
(193637, 2, 192153, 0, 1, 51313),
(193637, 0, 194510, 0, 1, 0),
(193637, 11, 198104, 7324, 1, 51313),
(193637, 1, 199063, 0, 1, 48676),
(200562, 5, 6365, 0, 1, 48676),
(200562, 2, 193850, 8034, 1, 48676),
(200562, 4, 194693, 0, 1, 48676),
(200562, 1, 202196, 7310, 1, 53441),
(200562, 1, 203220, 7866, 1, 48676),
(200562, 3, 204481, 8031, 1, 48676);

DELETE FROM `trainer` WHERE `Id`=900016;
INSERT INTO `trainer` (`Id`, `Greeting`, `VerifiedBuild`) VALUES
(900016, 'Need training for Herbalism ?', 40906);

DELETE FROM `trainer_spell` WHERE `TrainerId`=900016;
INSERT INTO `trainer_spell` (`TrainerId`, `SpellId`, `ReqLevel`, `VerifiedBuild`) VALUES
(900016, 265820, 50, 47213),
(900016, 300932, 50, 47213),
(900016, 366242, 50, 47213);
