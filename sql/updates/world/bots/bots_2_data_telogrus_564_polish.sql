-- entry point, graveyard, two landing-line conversations, the stage 3 end hook.
-- Entry 1385.3 2859.2 (was 1381.51 2873.42); z 58.2 measured with .gps at the entry.
-- Graveyard 90555 moves with it (new migration; 2026_10_15_07 is applied and never edited).
-- CONVO_DURZAAN (stage 3) reports its end to the instance: portal 1 is refused until then.
-- 905310: portal 1 landing: 15160 (142674 'Even shattered as it is...', Durzaan) -> 15161 (142686, Alleria).
-- 905311: portal 3 landing: 15165 (142689 'There! Durzaan is using those forges...', Alleria); 15164 (905297) now ends after 142660, see the hotfixes migration.

DELETE FROM `conversation_actors` WHERE `ConversationId` IN (905310, 905311);
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`) VALUES
(905310, 905292, 2, 126470, 79003),
(905311, 905292, 2, 126470, 79003);

DELETE FROM `conversation_line_template` WHERE `Id` IN (15160, 15161);
INSERT INTO `conversation_line_template` (`Id`, `ActorIdx`) VALUES
(15160, 2),
(15161, 0);

DELETE FROM `lfg_dungeon_template` WHERE `dungeonId`=1616;
INSERT INTO `lfg_dungeon_template` (`dungeonId`, `name`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(1616, 'Telogrus Rift', 1385.3, 2859.2, 58.2, 2.25221);

DELETE FROM `world_safe_locs` WHERE `ID`=90555;
INSERT INTO `world_safe_locs` (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `Comment`) VALUES
(90555, 1622, 1385.3, 2859.2, 58.2, 0, 'Telogrus Rift Scenario - entry (items 555/564)');
