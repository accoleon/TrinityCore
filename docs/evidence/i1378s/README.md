# Item 1378: one week of Prey rewards, earned by hunting

Build: the slice at the promoted bots revision dae340e5197c, no code change. Six bots (Weekwar, Weekmage, Weekhunt,
Weekrog, Weekpri, Weeklock) and one client paladin (Weekpal, self-bot), preyweek-1378.stage, `.bots cast <name>
1271453`, goal prey. 66 turn-ins, none differs from expected.md (turnins.md; preyweek.check).

## Results

| check | result | file |
|---|---|---|
| container, Mistcrests, shards, Remnants, Journey per turn-in | 66 of 66 as expected | turnins.md |
| chest equipment item level | 266 (12 chests), 279 (8), 292 (4) | chest-equipment.txt |
| chest and sack contents (one of each kind per bot; full backpacks) | gold 125/150/175, Marl 120/140/160 as expected | containers.txt |
| Great Vault World row | every snapshot: slot level = the 2nd, 4th, 8th best activity (279/292/305) | vault-progress.txt, before-reset.txt |
| client vault progress | 3 hunts: level 1, progress 3; 4: 5 and 1; 9: 5, 5, 1 | client-vault.txt |
| Journey rank on the client | 0 before, 1 after hunt 1, 2 after hunt 4 | vendor-client.txt |
| vendor | candlestick refused at rank 1 ("Item is locked."), bought at rank 2 | vendor-client.txt |
| Hunts Available bar | 11/15 after 4 hunts, 6/15 after 9 (widget 7517) | client-bar.txt |
| weekly reset | counters 0, table rows 0, vault generated for 7, new week's first hunt a chest and 5000 Journey | after-reset.txt, weekly-reset.txt |
| vault choices after the reset | item levels match the slot's source (bots: .vault info; client: C_Item) | after-reset.txt, client-vault.txt |
| vault claim on the client | NOT made: the claim screen draws no rewards | client-vault.txt |
| 16th hunt of the week | NOT reached: at most 11 of 15 in the run | |

Highest reward levels per difficulty for a pure week were not produced: a bot takes the lowest difficulty on offer.

## Weekly reset in a slice

`.debug questreset weekly` in the middle of a week clears the counters but leaves the vault week open: the period comes
from the stored next reset time. This run set the slice's `Quests.DailyResetTime = 23` and ran the command once before
hunting (next reset the same day, so hunts count in the week before), restored 3, and ran the command again after.

## Found, not fixed

- Vault claim screen: with unclaimed rewards `Blizzard_WeeklyRewards.lua:426` raises "SetFormattedText (string expected,
  got nil)" in `WeeklyRewardsFrame:Refresh`; `C_WeeklyRewards.GetActivities(3)` has no `raidString` there, so the raid
  and World rows stay empty. The server side is `PlayerWeeklyRewards::SendProgress` / `SendRewards`
  (game/MythicPlus/WeeklyRewards.cpp). Cause on the server side not found.
- A character on the upper floor of Astalor's Sanctum (the vendors, z 46.93) has no path to the Hunt Table (z 25.3): the
  walk ends "off_island" and island recovery teleports it to a graveyard near Westfall (vendor-floor-island.txt).
- The self-bot camera was refused 8 offers in a row after its first login (Prey.table.refused), then accepted the same
  way after the client had opened the table and accepted once itself; cause not found.
- Hunt 91269 (Voidstorm side, map 2694) was dropped three times with travel_failed, walk (-277, -365) to (-481, 1265).
- Weeklock (destruction warlock) lost fights and reached 4 hunts.
- DBErrors.log (dberrors.txt): 4 deadlocks on `DELETE FROM item_loot_money` while the chests were opened by command,
  `graveyard_zone` has no Alliance graveyard for zone 15969, two waypoint paths missing. No Prey line.
