# Idle self-bot readings (slice-i1587, rev 760f5168baaa, UTC)

Character Andra, Protection Paladin (spec 66, level 90), `.bots self on`, finder dungeon 3051 Normal, Tank only.
Find Group click (last client input): 09:14:33.

| UTC | source | reading |
|---|---|---|
| 09:14:33 | Server.log | `Player-1-00000004 joined (player), Members: Andra. Dungeons (1): 3051` |
| 09:19:34 | Bots.log (wait matched) | `Bot 'Andra' self_bot: client AFK ignored` |
| 09:19:36 | .wth req=4 | `{"afk":true,"chatafk":true,"z":"Den of Nalorakk"}`; saveall: playerFlags & 2 = 0 |
| 09:44:33-09:45:20 | Bots.log | `Bot 'Andra' self_bot: client idle logout refused` (no LogoutResponse sent) |
| 09:45:24 | .wth req=5 | `{"afk":true,"z":"Den of Nalorakk"}`, no CAMP/QUIT popup, client in world |
| 09:49:54 | bots-events | Group.run.end ended_by finished, done 3/3, pulls 50, deaths 0, wipes 0, seconds 2116 |
| 09:50:39 | .wth req=7 | `{"afk":false,"chatafk":false,"z":"Eversong Woods"}` (after the run's port out) |
| 10:14:45 | .wth req=12 | `{"afk":false,"chatafk":false,"inworld":true,"name":"Andra","z":"Eversong Woods"}` |
| 10:14:50 | idle-selfbot.check | 6 passed, 0 failed |
