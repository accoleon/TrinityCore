-- Item 564 (retail video 2): entry point, graveyard, two landing-line conversations, the stage 3 end hook.
-- Entry 1385.3 2859.2 (was 1381.51 2873.42); z 58.2 measured with .gps at the entry.
UPDATE `lfg_dungeon_template` SET `position_x` = 1385.3, `position_y` = 2859.2, `position_z` = 58.2 WHERE `dungeonId` = 1616;
-- Graveyard 90555 moves with it (new migration; 2026_10_15_07 is applied and never edited).
UPDATE `world_safe_locs` SET `LocX` = 1385.3, `LocY` = 2859.2, `LocZ` = 58.2, `Comment` = 'Telogrus Rift Scenario - entry (items 555/564)' WHERE `ID` = 90555;

-- CONVO_DURZAAN (stage 3) reports its end to the instance: portal 1 is refused until then.
UPDATE `conversation_template` SET `ScriptName` = 'conversation_telogrus_durzaan' WHERE `Id` = 905293;

-- 905310: portal 1 landing: 15160 (142674 'Even shattered as it is...', Durzaan) -> 15161 (142686, Alleria).
-- 905311: portal 3 landing: 15165 (142689 'There! Durzaan is using those forges...', Alleria); 15164 (905297) now ends after 142660, see the hotfixes migration.
DELETE FROM `conversation_template` WHERE `Id` IN (905310, 905311);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(905310, 15160, 0, 0, 'conversation_telogrus_plain', 0),
(905311, 15165, 0, 0, 'conversation_telogrus_plain', 0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (15160, 15161);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(15160, 0, 2, 0, 0, 0),
(15161, 0, 0, 0, 0, 0);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (905310, 905311) AND `Idx` = 2;
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(905310, 905292, 0, 2, 126470, 79003, 0, 0, 0),
(905311, 905292, 0, 2, 126470, 79003, 0, 0, 0);
