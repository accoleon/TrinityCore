# The Arms Warrior's first deaths at Den of Nalorakk +20

Eight whole keys of route `blood`, played on commit 37769d678ec6. Commit 002c5fb35890 came after them and no key has been played on it: it puts the rotation's
charges under the landing rule, which the wave's one Warrior death got past.

## Logged Warriors against ours (forty earlier keys)

| | +20 logs | ours |
|---|---|---|
| Heroic Leap per 1500 s | 3.7 to 9.4 | 23.4 |
| Charge per 1500 s | 21 to 32 | 40 |
| Leap landing, median yards to the tank | 6 to 17 | 12.3 |
| Leap landing over 40 yd from the healer | about 4 of 54 | 42 of 984 |
| Die by the Sword per 1500 s; median health at the press | 3.7 to 7.9; 82 % | 10.4; 100 % |
| Defensive Stance per 1500 s | 5.6 to 15.9 | 31.8 |
| Spell Reflection per 1500 s | 13.5 to 16.8 | 28.7 |
| Intervene, Ignore Pain | 0 | 0 |
| Damage taken, thousand a minute | 2712 | 1627 |
| Arc Lightning begun, completed | 79, 1 | about 230, 15 |
| Warriors hit by Poison Spear Volley | 0 | 2 (and 2 Rogues) |

The Warrior takes less damage than a logged one; it dies to bursts.

## Causes

| cause | proof | change | state |
|---|---|---|---|
| A gap closer at a creature that still walks to the tank | two deaths after leaps of 34 yd at a victim on its way to the tank; one in the wave after a Charge | `BotAI::RefusedLanding`, `BotGapCloser::Refuses` | movement layer played, rotation layer not played |
| The spots of a cast are dropped as the cast ends | two members walked back into their spots within 0.1 s of the cast's end, and neither had a hazard row after it, though both stood inside. The long map update behind it is inferred from the code | `SpotTiming`, `SpotsStrikeAtMs` | played: no volley hit in eight keys, one key of eight before |
| A member in water below the fight has no walk back | `chase_short` with one polygon, `swimming` true, 20 s in place, then Ravenous Bellow | `BotAI::SwimBack` | not seen in the wave (no `swim_back` row) |
| An external kept for a window goes out too late for a burst | Blessing of Sacrifice ordered 0.98 s before the fall by a Paladin in a cast | `Config::KeptLateMs` | played; no Primal Echo with Arc Lightning death, but Arc Lightning landed 5 times against 15, so the pair was rarer too |

The value rule summed two hits of different casters already (`InDanger`, `BlowAhead`, `KeepsHealth`); a unit test holds it.

## Open

- Why an Arc Lightning is left to land: its caster stands 30 to 50 yd off and every kicker is out of reach or recovering.
- One spear hit on two members that had no way out: every tested path from the ledge they stood on was refused.
- One Territorial Matriarch swing on a Warrior 7 yd from the tank with no gap closer before it.
- Die by the Sword goes out at full health, far more often than in the logs.
- Key `are` of the earlier wave: The Hoardmonger took 271 s because its Warrior died 16 s into the fight. On the ridge the tank stood from 901 to 960 s
  before a corridor two Glacial Revenants walk (`corridor shut by a patrol`): it planned a way round every few seconds, hardly walked, and lost the calm between two storms.

## Files

`tables/qm-keys.txt` and `tables/pu-keys.txt`: every key with its deaths, the hits before them and what was last used. `tables/rot.txt`: the rotation's charges per
wave. `report.md`: the set beside the earlier one. `readers/`: the scripts. `set.stage`: the parties.
