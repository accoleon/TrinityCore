# i1903la: Den of Nalorakk's enemy abilities against seven logged +24 runs

Seven +24 logs (two Brewmaster, four Guardian, one Blood tank) against party run 12 (`../i1903jx/party-run-12/`, six +24 and six +20 keys, build c4502c9a05e) and two
short waves on the corrected builds. No +24 party of run 12 reached the Sentinel, so the Sentinel, Nalorakk's arena and Nalorakk are ours at +20, sizes brought to +24
by the measured ratio 1.549 (`sizes.txt`).

| file | content |
|---|---|
| `rank.txt` | every creature and ability by the damage the difference makes, logs' median and range, before, after, verdict |
| `timing-24.txt`, `timing-20.txt` | casts a unit, first cast, interval, cast time, completed share, players a hit, tank share, hit size: logs / ours |
| `sizes.txt` | each spell's hit over its DB2 base points; melee swing sizes and landed share |
| `wind_logs.txt`, `first_wind.txt`, `shelters.txt` | Harsh Winds in the logs: ticks, the members' positions at the first wind, the shelter patches |
| `outcomes.txt` | hit, dodge, parry, miss of each ability on the tank |
| `swings.txt`, `ward.txt`, `dispels.txt`, `fury.txt` | the Avatar's and Terra Rumbler's rates without idle stretches, the ward's shield, what ends Cryo Surge, Echoing Fury's start |
| `after.txt` | the corrected builds: run 2 the wind and the swings, run 3 Shoot (the archive names both waves' parties by the second's suffixes) |

## How sizes compare

The log's `unmitigatedAmount` is the spell's data: 77.3 thousand a base point for creatures, 74.1 for bosses, 75 % of it in the four Guardian runs. Our archive's
`original` is after armor, versatility and defensives, so its median reads 0.55 to 0.95 of the log. Our largest hits reach the data's value for spells that armor does
not reduce; no spell needed a new size.

## Corrected

1. **Harsh Winds 1252825** struck the whole of Enduring Winter. In four of the six logs with a wind phase the parties stand in the open snow at x 4342 to 4367 for
   the first wind without a tick; it strikes members at x 4371 and beyond in the other two. Two of those four phases (Gua-1, Gua-4) rest on one late tick and may be off by up to 10 s; Blood and Gua-3 stand on three applications each. It now starts at x 4369, and the bots' shelter orders read the same line.
   Ticks in a party's first wind: logs 0, 0, 0, 0, 14, 16; before 10 to 50 (median 33); after 15, 9, 14, none before x 4369.
   The eleven shelter patches hold: 276 unexposed member-seconds inside them, 4 exposed.
2. **Shoot 1246847** (Bonded Beasttamer) could not be dodged. Logs: 284 dodges, no parry, in 962 shots; landed share 0.43 and 0.50 with a Brewmaster. Before 0.96, after
   0.43 (104 dodged, 84 hit, 8 missed); landed a unit-minute 8.0 and 6.6 against the Brewmaster runs' 7.6 and 8.8. The rule is in `Unit::MeleeSpellHitResult`, for a creature that no player
   controls; a spell with SPELL_ATTR7_NO_ATTACK_DODGE keeps its immunity. It holds for every creature's ranged-class ability in the game; the logs show it for this one.
3. **Magma Totem 248666, Bonded Beasttamer 245145, Fractured Shivercore 244759** swung in melee; no log has a swing of theirs. After: none while the Beasttamers shot 461 times. The
   Shivercore was not fought on the corrected build.

## Not the creature

- Rumbling Ward, the Avatar's and the Terra Rumbler's swings: timers, shield (20 % of maximum health in all 114 broken wards) and swing interval are equal; without idle stretches the rates are.
- Cryo Surge: 56 of 63 are dispelled in the logs, at a median 1.1 s; ours tick up to 11 times.
- Frostbite follows landed swings. The Brewmaster's landed share is 0.42 in the logs, ours 0.39 on Frostfangs.
- Echoing Fury starts 3.37 s after the aura here, 4.13 s in the logs (3.30 to 5.36): inside their range, left.

## Left

- Resourceful Measures: retail casts 1235072, 1235075 and 1235076, one a supply pile; ours casts 1235072 three times. No damage. These two ids and 1243273, the cast that triggers Fury of the War God 1243011, are the logged spell ids no script, SQL row or timer of ours names; no logged creature is missing.
- Loa Speaker Nanea swings 11.8 times a minute (logs 5.1); 2 of 44 landed. Her Lightning Bolt comes every 8.1 s (logs 7.3).
- Winter's Shroud every 6.2 s (logs 7.3, 7.0 to 8.5).
- Our Brewmaster is hit by 32 of 211 Sentinel swings and 1 of 38 of Nalorakk's in the three +20 keys read (logs' Brewmasters 54 of 152, 13 of 27). Not traced: the share is the tank's own dodge, and the Hoardmonger's is close (95 of 272 against 88 of 220).
