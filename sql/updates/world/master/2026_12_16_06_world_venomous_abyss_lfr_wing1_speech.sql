-- The Venomous Abyss raid finder wing 1 speech: the client conversations (actors are the conversation's own
-- objects, NoActorObject) and Nek'zali's lone creature_text lines. Orweyna (259414) is not spawned on map 3004.

DELETE FROM `conversation_template` WHERE `Id` BETWEEN 921911 AND 921923;
DELETE FROM `conversation_actors` WHERE `ConversationId` BETWEEN 921911 AND 921923;
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(921911, 93994, 0, 0, '', 0),
(921912, 94001, 0, 0, '', 0),
(921913, 92663, 0, 0, '', 0),
(921914, 92665, 0, 0, '', 0),
(921915, 92666, 0, 0, '', 0),
(921916, 92673, 0, 0, '', 0),
(921917, 91742, 0, 0, '', 0),
(921918, 93213, 0, 0, '', 0),
(921919, 92940, 0, 0, '', 0),
(921920, 97721, 0, 0, '', 0),
(921921, 92968, 0, 0, '', 0),
(921922, 94003, 0, 0, '', 0),
(921923, 97054, 0, 0, '', 0);
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(921911, 0, 0, 0, 259319, 0, 1, 0, 0),
(921911, 0, 0, 1, 259414, 0, 1, 0, 0),
(921912, 0, 0, 0, 259319, 0, 1, 0, 0),
(921912, 0, 0, 1, 259414, 0, 1, 0, 0),
(921913, 0, 0, 2, 259927, 0, 1, 0, 0),
(921914, 0, 0, 2, 259927, 0, 1, 0, 0),
(921915, 0, 0, 2, 259927, 0, 1, 0, 0),
(921916, 0, 0, 2, 259927, 0, 1, 0, 0),
(921917, 0, 0, 2, 259927, 0, 1, 0, 0),
(921918, 0, 0, 2, 259927, 0, 1, 0, 0),
(921918, 0, 0, 3, 263972, 0, 1, 0, 0),
(921918, 0, 0, 4, 263973, 0, 1, 0, 0),
(921918, 0, 0, 5, 263974, 0, 1, 0, 0),
(921919, 0, 0, 2, 259927, 0, 1, 0, 0),
(921920, 0, 0, 6, 263473, 0, 1, 0, 0),
(921921, 0, 0, 2, 259927, 0, 1, 0, 0),
(921922, 0, 0, 0, 259319, 0, 1, 0, 0),
(921923, 0, 0, 0, 259319, 0, 1, 0, 0),
(921923, 0, 0, 1, 259414, 0, 1, 0, 0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (93994, 93995, 93996, 93997, 94001, 94002, 92663, 92664, 92665, 92666, 92673, 92674, 91742, 91743, 91744, 93213, 92901, 93214, 93215, 92903, 92902, 92940, 92941, 97721, 97722, 92968, 92969, 94003, 97054, 97055);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(93994, 0, 1, 0, 0, 0),
(93995, 0, 0, 0, 0, 0),
(93996, 0, 0, 0, 0, 0),
(93997, 0, 0, 0, 0, 0),
(94001, 0, 0, 0, 0, 0),
(94002, 0, 1, 0, 0, 0),
(92663, 0, 2, 0, 1, 0),
(92664, 0, 2, 0, 1, 0),
(92665, 0, 2, 0, 1, 0),
(92666, 0, 2, 0, 1, 0),
(92673, 0, 2, 0, 1, 0),
(92674, 0, 2, 0, 1, 0),
(91742, 0, 2, 0, 1, 0),
(91743, 0, 2, 0, 1, 0),
(91744, 0, 2, 0, 1, 0),
(93213, 0, 3, 0, 1, 0),
(92901, 0, 2, 0, 1, 0),
(93214, 0, 4, 0, 1, 0),
(93215, 0, 5, 0, 1, 0),
(92903, 0, 2, 0, 1, 0),
(92902, 0, 2, 0, 1, 0),
(92940, 0, 2, 0, 1, 0),
(92941, 0, 2, 0, 1, 0),
(97721, 0, 6, 0, 1, 0),
(97722, 0, 6, 0, 1, 0),
(92968, 0, 2, 0, 1, 0),
(92969, 0, 2, 0, 1, 0),
(94003, 0, 0, 0, 0, 0),
(97054, 0, 1, 0, 0, 0),
(97055, 0, 0, 0, 0, 0);

DELETE FROM `creature_text` WHERE `CreatureID` = 259927 AND `GroupID` BETWEEN 0 AND 4;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(259927, 0, 0, 'De first coil unwinds. De temple draws breath once more...', 12, 0, 100, 0, 0, 344696, 0, 310491, 0, 'Nek''zali Stage One, first Soulcoil Ignition'),
(259927, 1, 0, 'Oooh... You feel de coils slither in?', 12, 0, 100, 0, 0, 344912, 0, 313238, 0, 'Nek''zali Stage One, second Soulcoil Ignition'),
(259927, 2, 0, 'Awaken, Ula''tek! Awaken!', 12, 0, 100, 0, 0, 345113, 0, 313229, 0, 'Nek''zali Stage Two, after the Uncoiling'),
(259927, 3, 0, 'Ula''tek!', 12, 0, 100, 0, 0, 345143, 0, 313227, 0, 'Nek''zali death'),
(259927, 4, 0, 'Come now, you guard-dogs... bite de hand dat buried you!', 12, 0, 100, 0, 0, 344688, 0, 312996, 0, 'Nek''zali Stage Two, first Restless Amani rise');
