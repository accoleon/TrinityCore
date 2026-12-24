-- How long the lines of the defenders at the Sunwell in Relinquishing Relics (86902) are spoken. Neither the client's data nor a hotfix has a
-- length for them, and without one the lines of a talk follow each other at once. The lengths are estimates: 50 ms a letter.
DELETE FROM `broadcast_text_duration` WHERE `BroadcastTextID` IN (293980, 294104, 294108, 294112, 294116, 294117, 294118);
INSERT INTO `broadcast_text_duration` (`ID`, `Locale`, `Duration`, `BroadcastTextID`, `VerifiedBuild`) VALUES
(99293980, 1, 5700, 293980, 0),
(99294104, 1, 3200, 294104, 0),
(99294108, 1, 5200, 294108, 0),
(99294112, 1, 4600, 294112, 0),
(99294116, 1, 5700, 294116, 0),
(99294117, 1, 7200, 294117, 0),
(99294118, 1, 3600, 294118, 0);
