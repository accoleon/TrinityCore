-- How long the lines of the defenders at the Sunwell in Relinquishing Relics (86902) are spoken. Neither the client's data nor a hotfix has a
-- length for them, and without one the lines of a talk follow each other at once. The lengths are estimates: 50 ms a letter.
-- The row ids stay near the client's own: the server holds one pointer for every id up to the largest.
DELETE FROM `broadcast_text_duration` WHERE `BroadcastTextID` IN (293980, 294104, 294108, 294112, 294116, 294117, 294118);
INSERT INTO `broadcast_text_duration` (`ID`, `Locale`, `Duration`, `BroadcastTextID`, `VerifiedBuild`) VALUES
(1293980, 1, 5700, 293980, 0),
(1294104, 1, 3200, 294104, 0),
(1294108, 1, 5200, 294108, 0),
(1294112, 1, 4600, 294112, 0),
(1294116, 1, 5700, 294116, 0),
(1294117, 1, 7200, 294117, 0),
(1294118, 1, 3600, 294118, 0);
