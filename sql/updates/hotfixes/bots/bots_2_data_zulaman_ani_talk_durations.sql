-- How long the lines of Ani's quest line in Zul'Aman (92450-92453) are spoken. Neither the client's data nor a hotfix has a length for
-- them, and without one the lines of a talk follow each other at once. The lengths are estimates: 50 ms a letter, which gives the talks the length
-- they have on retail.
-- The row ids stay near the client's own: the server holds one pointer for every id up to the largest.
DELETE FROM `broadcast_text_duration` WHERE `BroadcastTextID` IN (302273, 302421, 302422, 302423, 302450, 303870, 303988, 303989, 303990, 303993, 303994, 303996, 303999, 304002, 304502, 304503, 304504, 304505, 304507, 304508, 304509, 304510, 304513);
INSERT INTO `broadcast_text_duration` (`ID`, `Locale`, `Duration`, `BroadcastTextID`, `VerifiedBuild`) VALUES
(1302273, 1, 700, 302273, 0),
(1302421, 1, 1600, 302421, 0),
(1302422, 1, 2300, 302422, 0),
(1302423, 1, 1600, 302423, 0),
(1302450, 1, 2000, 302450, 0),
(1303870, 1, 600, 303870, 0),
(1303988, 1, 1600, 303988, 0),
(1303989, 1, 1200, 303989, 0),
(1303990, 1, 700, 303990, 0),
(1303993, 1, 600, 303993, 0),
(1303994, 1, 2400, 303994, 0),
(1303996, 1, 1000, 303996, 0),
(1303999, 1, 600, 303999, 0),
(1304002, 1, 1700, 304002, 0),
(1304502, 1, 2100, 304502, 0),
(1304503, 1, 2400, 304503, 0),
(1304504, 1, 600, 304504, 0),
(1304505, 1, 800, 304505, 0),
(1304507, 1, 600, 304507, 0),
(1304508, 1, 600, 304508, 0),
(1304509, 1, 700, 304509, 0),
(1304510, 1, 3200, 304510, 0),
(1304513, 1, 800, 304513, 0);
