-- Default named talent builds (BotTalentMgr::FindDefaultNamed): a `<name>-default` row is the spec's build for a
-- bot with no override when the spec has no compiled leveling build (Devastation, Devourer), and at the maximum
-- level otherwise (Affliction: the Hellcaller tree's Wither). Export strings from SimulationCraft's Midnight profiles.
DELETE FROM `bot_talent_named_build` WHERE `name` IN ('devastation-default','devourer-default','affliction-default');
INSERT INTO `bot_talent_named_build` (`name`,`spec_id`,`export_string`,`source`) VALUES
('devastation-default',1467,'CsbBAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAzMDMDzgBmZGjZaYmpZMWmxMzMz8AzMzAmxMGzMLzMDMwYwCsMGN2GQmBBbYGMzghB','SimulationCraft profiles/MID1/MID1_Evoker_Devastation.simc'),
('devourer-default',1480,'CgcBAAAAAAAAAAAAAAAAAAAAAAAWMzMzMzMzMwMAAAAAAALzYMYGAAAAAAAAmxMMmZmZYmZGzsNzYsptFAEwAMjZmZbmZa2mZbmZMjBA','SimulationCraft profiles/MID2/MID2_Demon_Hunter_Devourer.simc'),
('affliction-default',265,'CkQAAAAAAAAAAAAAAAAAAAAAAwMzMzoZhhZmZmlBAAYmZZWmZmlxAAWgBmFjGzAysBWGAAAmBAAmZAzMjxYGmZMzMGMzMzAAmBG','SimulationCraft profiles/MID2/MID2_Warlock_Affliction_Hellcaller.simc');
