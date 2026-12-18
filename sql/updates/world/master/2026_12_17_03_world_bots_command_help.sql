-- `.help` text of the `.bots` verbs whose argument order is not obvious from the name: `teleport`, `invite`, `lfg`.

DELETE FROM `command` WHERE `name` IN ('bots teleport', 'bots invite', 'bots lfg', 'bots lfg join', 'bots lfg leave');
INSERT INTO `command` (`name`, `help`) VALUES
('bots teleport', 'Syntax: .bots teleport <botname> <x> <y> [z] [map]\n        .bots teleport <botname> <game_tele name>\n        .bots teleport <botname> quest <questId>\n        .bots teleport <botname> creature <entry>\n Teleports an online bot (or writes a parked bot''s position). The map id comes last; without it the bot''s current map is used, without z the ground height. Example: .bots teleport Andra -34 9.4 557.8 3004'),
('bots invite', 'Syntax: .bots invite <botname> [<leader>]\n Invites the bot into the leader''s group and accepts for it. In game the leader defaults to you; from the console the leader (an online character) is required. Example: .bots invite Andra Tankchar'),
('bots lfg', 'Syntax: .bots lfg join|leave ...\n The dungeon finder queue of an online player''s character (the client''s own, a self-bot''s), as the client''s Find Group sends it.'),
('bots lfg join', 'Syntax: .bots lfg join <character> <dungeonId> [tank|healer|damage]\n Queues the online player character for one finder dungeon (an LFGDungeons id: a dungeon, a random entry or a raid finder wing) in the given role, else its active specialization''s role. A group''s leader queues its group (role check). Prints the join result: ok, or the LfgJoinResult name and each member''s lock reason for that dungeon. Example: .bots lfg join Tankchar 12 tank'),
('bots lfg leave', 'Syntax: .bots lfg leave <character>\n Takes the character (or the group it leads) out of the finder queue, role check or proposal.');
