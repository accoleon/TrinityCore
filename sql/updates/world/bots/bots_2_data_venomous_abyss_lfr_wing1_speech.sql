-- The Venomous Abyss raid finder wing 1 speech: the client conversations (actors are the conversation's own
-- objects, NoActorObject) and Nek'zali's lone creature_text lines. Orweyna (259414) is not spawned on map 3004.

DELETE FROM `conversation_actors` WHERE `ConversationId` IN (921911, 921912, 921913, 921914, 921915, 921916, 921917, 921918, 921919, 921920, 921921, 921922, 921923);
INSERT INTO `conversation_actors` (`ConversationId`, `Idx`, `CreatureId`, `NoActorObject`) VALUES
(921911, 0, 259319, 1),
(921911, 1, 259414, 1),
(921912, 0, 259319, 1),
(921912, 1, 259414, 1),
(921913, 2, 259927, 1),
(921914, 2, 259927, 1),
(921915, 2, 259927, 1),
(921916, 2, 259927, 1),
(921917, 2, 259927, 1),
(921918, 2, 259927, 1),
(921918, 3, 263972, 1),
(921918, 4, 263973, 1),
(921918, 5, 263974, 1),
(921919, 2, 259927, 1),
(921920, 6, 263473, 1),
(921921, 2, 259927, 1),
(921922, 0, 259319, 1),
(921923, 0, 259319, 1),
(921923, 1, 259414, 1);

DELETE FROM `conversation_line_template` WHERE `Id` IN (91742, 91743, 91744, 92663, 92664, 92665, 92666, 92673, 92674, 92901, 92902, 92903, 92940, 92941, 92968, 92969, 93213, 93214, 93215, 93994, 93995, 93996, 93997, 94001, 94002, 94003, 97054, 97055, 97721, 97722);
INSERT INTO `conversation_line_template` (`Id`, `ActorIdx`, `ChatType`) VALUES
(91742, 2, 1),
(91743, 2, 1),
(91744, 2, 1),
(92663, 2, 1),
(92664, 2, 1),
(92665, 2, 1),
(92666, 2, 1),
(92673, 2, 1),
(92674, 2, 1),
(92901, 2, 1),
(92902, 2, 1),
(92903, 2, 1),
(92940, 2, 1),
(92941, 2, 1),
(92968, 2, 1),
(92969, 2, 1),
(93213, 3, 1),
(93214, 4, 1),
(93215, 5, 1),
(93994, 1, 0),
(93995, 0, 0),
(93996, 0, 0),
(93997, 0, 0),
(94001, 0, 0),
(94002, 1, 0),
(94003, 0, 0),
(97054, 1, 0),
(97055, 0, 0),
(97721, 6, 1),
(97722, 6, 1);

DELETE FROM `conversation_template` WHERE `Id` IN (921911, 921912, 921913, 921914, 921915, 921916, 921917, 921918, 921919, 921920, 921921, 921922, 921923);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`) VALUES
(921911, 93994),
(921912, 94001),
(921913, 92663),
(921914, 92665),
(921915, 92666),
(921916, 92673),
(921917, 91742),
(921918, 93213),
(921919, 92940),
(921920, 97721),
(921921, 92968),
(921922, 94003),
(921923, 97054);

DELETE FROM `creature_text` WHERE `CreatureID`=259927;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `Sound`, `BroadcastTextId`, `comment`) VALUES
(259927, 0, 0, 'De first coil unwinds. De temple draws breath once more...', 12, 100, 344696, 310491, 'Nek\'zali Stage One, first Soulcoil Ignition'),
(259927, 1, 0, 'Oooh... You feel de coils slither in?', 12, 100, 344912, 313238, 'Nek\'zali Stage One, second Soulcoil Ignition'),
(259927, 2, 0, 'Awaken, Ula\'tek! Awaken!', 12, 100, 345113, 313229, 'Nek\'zali Stage Two, after the Uncoiling'),
(259927, 3, 0, 'Ula\'tek!', 12, 100, 345143, 313227, 'Nek\'zali death'),
(259927, 4, 0, 'Come now, you guard-dogs... bite de hand dat buried you!', 12, 100, 344688, 312996, 'Nek\'zali Stage Two, first Restless Amani rise');
