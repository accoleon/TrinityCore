# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run11-class/`

| file | md5 | what |
|---|---|---|
| bots-events.attempt1.sqlite | 96b55ed0a331bac3a607e37b965c7875 | attempt 1 boot (a9a1fea6dc + Fury DSL 109561c887): The Coiled Altar kill 271 s, Ula'tek wipe 305 s |
| Server.attempt1.log | f563c375d517ed62c3277382481b06a6 | the same boot's Server.log |
| bots-events.attempt2.sqlite | f7286273da85d4d2046348ebdc1ffd3e | attempt 2 boot (66a7af334f, final code): The Coiled Altar kill 272 s, Ula'tek kill 594 s, done dungeon 3319 (holds attempt 1 rows too: encounters 1-2) |
| Server.attempt2.log | 85023bf64e3f14c9182cb9747a56256d | attempt 2 boot Server.log |
| bots-events.attempt3.sqlite | 6d01c63318019647e0545cc96373b3f2 | attempt 3 boot (603ad3c10a, final code with the seated-drink cast hold and the Beacon of Light rule): The Coiled Altar kill 270 s, Ula'tek wipe 525 s (encounters 5-7; 1-4 are attempts 1-2) |
| Server.attempt3.log | 0c80b879f9969c18a181e5fde2cbe6ba | attempt 3 boot Server.log |

Staging deviations: this clone's pool created Benes (paladin), Shal (hunter), Raiford (rogue) at guids 91-93 in
place of run 10's Elgar, Jesse, Layton (staging files renamed). Bot.AutoLogin.Max 26 -> 30 in the slice's
bots.conf (the pool logged out roster bots over_max while Vpdkrune/Vpdkrunf were online); Bot.Raid.Enabled 1,
Bot.Raid.DungeonId 3319. The roster was logged in with `bots login` and given `bots goal <name> raiding`
(goal.out). Raiford had no gear lines in run 10: it got the Warcraft Logs Outlaw items except the main hand
(gear-raiford.staged.lines; 7 of 15 refused, inventory result 40, while the raid finder group formed), the
main hand stayed with autogear (mace 277799).
