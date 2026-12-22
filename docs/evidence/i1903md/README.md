# i1903md: battle resurrections, the seconds after a tank's death, stops for a creature at a member

No party ran on these corrections: unit tests, `replay.txt` and one boot are their only checks. Ours = the archives of i1903ks and i1903ky (party of a guid
block, its tank first). Logs = 89 ranked runs of the dungeon at +22 to +25 (`logs-deaths.txt`; 21 of them +24 or +25, none of those with a tank death).

## Battle resurrections

| | logs | ours before |
|---|---|---|
| charges | never more than 1 + one every 10 min (0 of 89 runs beyond it) | the same (`KEYSTONE_COMBAT_RESURRECTION_INTERVAL`): no change |
| deaths, tank / healer / damage dealer | 6 / 39 / 110 | 67 / 163 / 406 |
| landed on tank / healer / damage dealer | 4 / 24 / 70, resurrections after the fight included | 1 / 24 / 42 |
| after the death, median | 3.2 / 3.2 / 4.4 s, never under 1.3 s | 7.1 / 1.3-1.8 / 2.6-3.4 s, ordered at 0 ms |
| cast by | the tank 64 (Rebirth 20484 37, Raise Ally 61999 27), Intercession 391054 11, Feral 9, engineering 384893 7 | Intercession, Raise Ally, Rebirth |
| dead again within 30 s of it | 2 of 98 | healer 16 of 24, damage dealer 14 of 42 |

A damage dealer took the only charge the moment it died, the tank that died later found none. A cast cut short (seen 8 times) held the charge for 15 s.

Corrected (`BotBattleResRules`): tank and healer at once; a damage dealer after 1.5 s, and it leaves the last charge when it runs back within 30 s, the fight
ends within 12 s, or (looked at again) the tank or healer is below 35 % health; nobody in a fight without a tank and with under half the party standing. The raiser with a spell cast at
once comes first. A cut cast is ordered again after 0.7 s. A raised healer or damage dealer accepts once a tank stands or no creature is within 10 yd of the corpse, 5 s at most.
The raised member casts its own defensive in its first 6 s.

## After the tank's death

| log | tank down | what the others did | end |
|---|---|---|---|
| x31kmyYL2fMKCw6T#44 +23 | 3.1 s | Arms took the swings: Die by the Sword 0.9 s; Thunderstorm 1.4, Capacitor Totem 2.5, Kidney Shot 4.7, Hammer of Justice 5.4, Shockwave 5.6; Evasion 1.3; Shadowmeld 6.3 once the tank stood | nobody else died |
| Dm3cr8GVJHMjTbvn#5 +23 | 2.6 s | one creature; Havoc died at 1.5 s, raised 14.4 s | won |
| bz2d9JwW4fCaGH1M#10 +23 | 3.3 s | Arms died at 1.5 s; Rogue Sprint, Elemental Ghost Wolf and Earth Elemental, dead at 5.5 s (Reincarnation) | won |
| bXHfxN6ktgDYCcT4#32 +23 | 12.5 s | creatures dead with the tank | raised after the fight |
| Xvhg2jAG81mqcQf3#16 +23, KP7k1TCHX6WcaZMv#24 +22 | - | all dead within 4 s; nobody left alive | wipe, no charge spent |

The raised tank's first casts: its area threat at 1-3 s, taunt, then a wall (Icebound Fortitude, Barkskin). `logs-tank-deaths.txt` has every cast.

Corrected (`BotAfterTankRules`, `BotAfterTankOrders`), planned every 200 ms: **hold** (the hardest to kill with its defensives, weighted to the one the creatures turned to; never the healer),
**raise**, **drop** (table `bot_peel_spell`, only when another member holds), **away** (back over the cleared route to 18 yd from the creatures), **fight**. The wipe is called
with no tank, no healer and nobody to raise.

## Stops

`BotPickUpRules::NeedsStop` / `BotRotationMgr::PlanLooseStops`: one stop a party at a time for a creature that reaches a member within 2.5 s and that neither the ready taunt nor the tank's
strikes (8 yd) answer; with no tank every creature on a member, so the area stops follow one another. Not on one that is immune, held or has a stop under way. Roots are not in the list of stops.

## Replay (`deaths.py`, `replay.cpp`, `replay.txt`)

- 37 tank deaths with at most one death in the 15 s before and somebody alive: 116 orders, one for each living member. The defensives and the raiser's cooldown are taken as ready; positions are the recorded ones.
- 67 stored charges (2 s after the death): 49 stay with their target (24 healers, 24 damage dealers, the tank); 18 are kept from a damage dealer and go to that party's next
  death the rule raises: 10 healers, 1 tank, 7 damage dealers. The deaths are taken as recorded, the next charge as 10 min off.

## Unit tests

`BotBattleResRules`, `BotAfterTankRules`, `BotPickUpRules`, `BotStrikeAreas` (the lookup of `bot_spell_strike_area`: the row with the aura first, in either order), `BotRecoveryRules`,
`BotResourceOrders`, `BotOrderBoard`: 558 assertions in 85 cases passed. The full suite was not run.

## Venomfang Burst 1306639

The client data has it strike every enemy within 8 yd of its target (`SpellEffect` targets 53 and 16, radius 14), and no attribute, target restriction or aura option confines it to creatures in combat. The server does the
same: no change. Whether a retail burst ever woke a waiting creature was not read from a log.

## Read in the next party run

| correction | event |
|---|---|
| which death gets the charge | `controller` `battle_res_hold` `reason` keep, wait, lost with `run_back_s`, `fight_left_s`; `order` kind battle_res by `target_role`; `recovery` `call` `charge_kept` |
| the cut cast | `order` battle_res `missed` / `no_outcome` about 1 s after `fired`, a second order after it |
| the raised member | `death` `resurrection_waited`; `rotation` `after_tank_cast` with `raised` true; the next `death` `died` |
| after the tank's death | `controller` `after_tank` (one per member and change), `after_tank_end` `why`, `after_tank_wipe`; `rotation` `after_tank_cast` |
| stops | `controller` `loose_stop`; `rotation` `stop_cast` / `stop_dropped` with `loose` true |
| wipe called early | `wipe` `wipe` with `called` true |
