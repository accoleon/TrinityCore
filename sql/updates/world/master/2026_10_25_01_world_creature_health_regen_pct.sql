-- Item 852: the Vashj'ir quest enders (item 483) and Rhea's Badlands camp spawns (item 608) use the default health (curHealthPct NULL); their templates regenerate health.
UPDATE `creature` SET `curHealthPct` = NULL WHERE `guid` IN (99275068, 99275069, 99275070, 99275071, 99275072, 99275073) AND `id` IN (39881, 41324, 41600, 46654);
