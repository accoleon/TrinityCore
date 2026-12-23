# Item 1378: the rewards a week of Prey hunts did not give, and the weekly limit

## What was built, with its source

| reward or rule | value | source | how it was reached here |
|---|---|---|---|
| Nebulous Voidcore from the Great Vault | currency 3418 x1 (the slot still lists 3513) | BonusRoll.db2: every row spends 3418, none 3513 | vault claimed by clicks (vault-voidcore.test); its activity was staged with `.vault credit world 5` x3 and `.vault reset` |
| bonus roll after a Nightmare hunt | BonusRoll 262, cost 1, a Preyhunter's piece, Hero 1/6 (305), none twice before all have come | BonusRoll.db2 row 262; item text 280131; the currency's text names Nightmare hunts | turn-in, then the prompt's dice clicked on the client |
| Tormented Soul (257387) | reveals the next Nightmare target at once; Preyhunter's Hero Chest | item and spell 1306916, 1306918 | item staged with `.additem`, used and hunted by play |
| Afflicted Soul (257386) | the same with a Preyhunter's Champion Chest | item and spell 1306913, 1306917 | item staged, used and hunted by play; its chest was not seen, the week's bonus chest had been given |
| Prey: Anguish from Beyond (96528) | 35 Coffer Key Shards beside 100 Ossified Relic and 34g 16s | reward window and chat of the retail videos | reward window and turn-in (reward-96528.test); the quest was added and completed by command |
| hunts a week | 4, 10, 15 with Normal, Hard, Nightmare unlocked; a further hunt is refused | maxima of the client's three bars; a player's report of 0/4 after four Normal hunts with no further hunt; guide: 15 | limit.test |

Estimates and readings of the text: the Hero Chest's list, supplies and materials (those of the Champion Chest); one bonus
chest a week shared by both souls; the prompt at the turn-in; 10 for Hard is only the client's bar. Sources disagree about the
bonus roll below Nightmare: Wowhead's table lists one for each difficulty, the currency's text names Nightmare alone.

## The limit, before and after

| | before | after |
|---|---|---|
| server, Normal alone unlocked | 15 hunts (constant; read in the code, not played) | 4 of 4, refused (Soufour, account at difficulty 1): `week_limit` for each of the four Normal offers of a new day |
| server, all unlocked | 15 | 15 of 15, refused (Soufirst); the self-bot's table visit names `week_limit` for 91223 and 95023 |
| client bar, Normal alone | widget 7515, maximum 4, while 15 were allowed (set i1378s) | not seen on the client: its account has everything unlocked and the unlock never goes back |
| client, all unlocked | 15/15 before the first hunt | widget 7517 reads 0/15; the map still shows both hunts, a click opens the offer, Accept closes it, no quest starts, no error message |

At 0/15 the map covers the bar in the 1280x720 screenshot, so its value was read from the widget. What retail's client says
at a refused Accept has no source.

## Not built

- The souls' drop: Heavy Trunks of Bountiful Delves of tier 6 and up. The trunks have templates but no spawns here.
- Four currencies of 96528: no video shows more than Ossified Relics and shards.
- Hunts from Astalor beyond the limit: players mention them, no source describes them.
- The weekly supply limit of Nebulous Voidcores.

## The refused offers

The map shows a hunt when account data element 188 (unlocked difficulty) allows it. Reward spell 1271434 of quest 93086 sets it.
The stage verb `rewarded` set the quest alone, so a character of a stage file had no offer until its client did more.
The verb now casts a reward spell that saves a data element.

## The bonus roll's result on the client

SMSG_DISPLAY_TOAST carries BonusRoll in its first bit and Mailed in the item's (client image, reader 0x1405e3e00: the first
bit goes to +0x2c, which 0x142158e5b tests before it raises BONUS_ROLL_RESULT). The server had them swapped.
A toast of method Default (15) raises nothing.

## A day's offers

A character with everything unlocked runs out of offers before 15: Souhunt had none left at 9. The offers change with the
daily reset. To reach 15 in one session the slice's `Quests.DailyResetTime` was set to 23 and `.debug questreset daily` run once.

`hunts.py` brings each hunt of the client character to 100 progress and moves it to table and crystal; with `.cheat god on` the
bot AI accepts, fights and turns in. `crystals.tsv` is prey_hunt_target joined to prey_hunt_zone: rounded x and y, x, y, z, map, quest. play-log.txt has the server's
lines; its one vault line names the slot's currency 3513, the build of that moment; the client counted 3418. RAW-WINDOWS.md lists the screenshots, client logs and telemetry.
