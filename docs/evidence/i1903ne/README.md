# Bosses pulled beside a living pack (item 1903)

Base a04b42f8ee8161a810e6f58b4a227ab6591119fd. Code only: no party ran this build. "Before" are the eight keys of `../i1903mj`.

## What the logs do (`tables/alive.txt`, 12 timed runs +19..+25)

| boss | runs | alive at its first strike | first struck before the boss | dead after | player deaths in the 12 pulls |
|---|---|---|---|---|---|
| The Hoardmonger | 12 | Territorial Matriarch, Curious Yearlings, mostly also Thornclaw Gatherers and an Earthwhisper Tender | 10-66 s | Yearlings 5-22 s, others 40-131 s | 2 |
| Sentinel of Winter | 12 | 3 Frostfang, 2 Frigid Mauler; in 11 runs also the Terra Rumbler left of the pull before (17-61 % health) | 9-40 s | 18-98 s | 1 |
| Nalorakk | 11 (not +19) | 2 Bonded Beasttamer, 2 Loyal Saberfang, Stormbound Mystic | 26 s before to 9 s after | 28-207 s | 2 |

The carried creatures hit the tank only, but for the Terra Rumbler (1.3-25.8M on the others). Nalorakk's pack is struck 4-15 s after Loa Speaker
Nanea is beaten, in the seconds in which he cannot be attacked. No recorded player position lies outside the Vine Door as he is pulled
(`tables/door.txt`; several players have none in the window). Own summons (`tables/own.txt`): Fractured Shivercores 33M a run in the logs, 28M in ours: no gap.

## Why ours did not

1. The wave's driver switches the carry off for every party (`.bots dungeon carry <tank> off`, `RAW-WINDOWS.md`): the `into` of the route was never read.
2. Beside a living pack a boss came only with every healer at its out-of-combat `ready` line (mana 95 %), a load under half the tank's health, and
   no thought of the boss's own damage (`BotPrepOrders::NextBeside`, `BossHolds`).
3. Nalorakk counted as closed until the second he can be attacked, so his pack would have been fetched after it.
4. The guide's own route names no pull into Sentinel of Winter or Nalorakk.

## The rule

- `BotGatherCapacity::FitsBoss`: the pack and the boss projected together until the pack is dead, and the boss alone over the same seconds. Taken
  when the pack ADDS at most 32 % to the chance of a death and the tank's whole chance is at most 32 % (`BossTakesPack`).
- Why not the whole chance: the projection gives the boss ALONE, to its death, 81-100 % at The Hoardmonger and Nalorakk and 35-75 % at Sentinel of Winter
  (its rows hold damage the parties avoid or answer). In the keys 18 boss pulls had one wipe and one with a single death. A limit on the whole chance would refuse 10 of the
  13 carries, for the boss's own part.
- Asked once as the pack becomes the next pull (`BotCarryOrders::TakesPack`: a refused carry is fought where it stands) and again at the boss.
- A boss attackable within 30 s has its pack fetched meanwhile; it is not pulled while a door it shuts parts the party or the pack; the healer needs
  85 % mana (the Restoration parties ended bosses at 28-77 % from 90-100 %); the walk back with a carried pack is bounded by its length.

## Replay (`tables/replay.txt`; `readers/replay.py`, `readers/project.cpp` over the server's header)

The rule takes all 13 carries the routes name (added 1-6 %, tank 2-16 %): it does not discriminate between these keys. The saved seconds are an estimate
from the time in which only the carried pack was fought, less the fetch; nothing was measured with parties.

An earlier wave speaks against the +24 estimate: with The Hoardmonger's carry on, 0 of 7 first pulls were kills, 5 of 7 with it off (`../i1903ij`, `../i1903hv`).
Few of those carries had the pack beside the boss when it was pulled.

## Checks

`tables/unit-cases.txt`: the three touched case files. One build, one boot.
