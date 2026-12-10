-- Default named talent builds of Affliction and Windwalker: the Warcraft Logs Nek'zali raid finder loadout group (encounter 3470,
-- client loadout export string) with the highest median dps among groups of at least 10 players. Affliction takes the Hellcaller
-- group, Windwalker the Conduit of the Celestials group; each replaces the earlier most-common-loadout row.
DELETE FROM `bot_talent_named_build` WHERE `name` IN ('affliction-default', 'windwalker-default');
INSERT INTO `bot_talent_named_build` (`name`,`spec_id`,`export_string`,`source`) VALUES
('affliction-default',265,'CkQAAAAAAAAAAAAAAAAAAAAAAwMmZGNbMMzMzsMAAAzMLzyMzsMGAwCMwsY0YGAzCYZAAAYGAAYmBzMjxsZmhZGzMjBzMzAAMDMA','Warcraft Logs Nek''zali raid finder: Hellcaller loadout group with the highest median dps among groups of 10 or more players, 22 of 297 players, median dps 154792'),
('windwalker-default',269,'C0QAAAAAAAAAAAAAAAAAAAAAAMzYM2GGsMzMbzAAAAAAAAAAAAsMMaGzwwALzYYmZmhZbYGmFTAALmZbmZMmZGAALmllZZMBAAMGAzAMWGAzMzmLA','Warcraft Logs Nek''zali raid finder: Conduit of the Celestials loadout group with the highest median dps among groups of 10 or more players, 13 of 297 players, median dps 180811');
