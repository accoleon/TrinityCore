# Raw windows for docs/evidence/i1355b (item 1355)
Archive: stacks/evidence-archive-2026-12-02/docs/evidence/i1355b/
Binary: TrinityCore rev. 6228b21c27e0 (slice-i1355b; contains fix commits a3424db5b5 and 364ad2cc4a).
Window: queue 1796278971707 ms (Bot.Dungeon.DungeonId 3051 = Den of Nalorakk Normal, QueueWithoutPlayer 1, PartiesPerDungeon 3) .. 1796281900000 ms.
Parties Party-0-1/2/3 = instances 1/2/3 (Qatank/Qbtank/Qctank groups). `reload config` at ~1796281500000 added Logger.scripts=2,Server
(the Harsh Winds lines are DEBUG), which rotated the Server.log: the Server.log.* files hold the boot..reload part, with no Harsh Winds lines.
Server.log.* rotation stamps are container-local. bots-events.sqlite is a .backup copy.
- 74e5af99f2576eb51efab448dd7a5099  bots-events.sqlite
- 6884244a5e600f871741499ca3c9bdb0  Bots.log
- 8848a3b6c72244026de9229aea959bab  Bots.log.2026-12-03_06-10-28
- d8dbcd4db53c71276b6f20828bd1f9ba  Bots.log.2026-12-03_06-11-00
- 2420f57fdebbc308598c66b1fad34a1d  Bots.log.2026-12-03_06-22-52
- 2357a468b9c39037e80a925d7ff18eac  Bots.log.2026-12-03_07-03-55
- 25f98db60ba1fcab8bede454ac46f0a2  Server.log
- c8b4a4aa3a1165e1c4672a743d67faf8  Server.log.2026-12-03_06-10-28
- c2a3ba6136b7264a7c4cd5b7e254fd82  Server.log.2026-12-03_06-11-00
- 55819abe640c87c37743cfbe68bdb240  Server.log.2026-12-03_06-22-52
- bc977ef86713d239824f7ebaae727ffb  Server.log.2026-12-03_07-03-55
Reads: holds.py (passes 1-3), sight.py, r3.py; outputs holds-out.txt, sight-out.txt, r3-out.txt.
