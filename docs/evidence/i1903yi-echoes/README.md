# The Shaman's death to Overwhelming Onslaught: three Echoes nobody stopped

Den of Nalorakk +21, party log-22980036. The death is key nurb of i1903ye, 1499 s, build 1e8a2ecc96b.

## Cause

At Nalorakk's first Fury of the War God (58 s) a Stormbound Mystic of the pack still lived. Its swings kept the tank "held" (`TankFreeToBlock`), so the
tank got no order from the charge plan, and `tank_cover_stand` walked it 16 yd from Zul'jarra. The plan still gave it the Echoes, so the others kept clear.
Three Echoes reached Zul'jarra (60.1, 60.6, 61.3 s). Each Demoralizing Scream 1262253 raises damage taken by 10 % for 30 s, stacking.

- The screams took the Shaman from full to 3 % and the Rogue to 24 %: Lay on Hands went to the Rogue.
- The Shaman's ticks at 86 to 88 s were 380k each. At its next Onslaught, without the stacks, they were 290k: three are 871k of 1041k health.
- The barrier 1261781 stood on all five members at all three ticks (`Server.log`). The hit size is right: 1.00 of the logs (i1903ee), and after
  reductions 380k at three stacks is 1901k x 0.2.
- Of 110 earlier kills at +21 (`standing-i1903ye.txt`, `screams-earlier-sets.txt`) the tank was held during a running charge in 2, and screams came in nurb alone.

## The plan of defensives is not the cause

| Onslaught, 14 keys of i1903ye | hits | nothing standing | worst health, nothing standing | the same without nurb |
|---|---|---|---|---|
| Elemental | 84 | 31 | 0 % | 32 % |
| Holy | 84 | 37 | 8 % | 35 % |
| Arms | 84 | 32 | 43 % | 43 % |
| Blood | 84 | 10 | 64 % | 64 % |
| Subtlety | 84 | 0 | - | 65 % |

"Without nurb" is the lowest over all of that member's hits, covered or not. The logs leave this Onslaught bare more often than we do (`buttons.txt`, all 18 logs
at 20 and above): at the third one a button of its own or a group cooldown stands on the Elemental in 1 of 4, Arms 0 of 15, Holy 1 of 6; ours 2, 3 and 5 of 14.

Why nothing stood in nurb: Astral Shift had been pressed before the first Onslaught; Blessing of Sacrifice, Blessing of Protection and Lay on Hands
were 86, 225 and 222 s from ready 12 s before the death; Rallying Cry and Aura Mastery were spent. `external_wait: heal` therefore held back nothing.
Earth Elemental was refused because `GuardSpellHeld` keeps a planned one always, by design ("not for a death that is near").

## Change

`BotAICarried.cpp`, `TankFreeToBlock`: only a sender of the charge that still swings holds the tank. Other creatures follow the tank to Zul'jarra.

## Wave

Two servers at once, 21 parties each from after Loa Speaker Nanea to the boss's death (`set.stage`): 14 as logged, 7 with an unarmed Rogue and Warrior so the
pack lives at the first Fury. Tables: `fury.txt`, `standing-wave.txt`.

| | without (1fcb03fa0b15) | with (b4ef378c58f) |
|---|---|---|
| Furies with another creature on the tank | 6 | 8 |
| of them tank held | 6 | 0 (Fisher p 0.0003) |
| of them with a Scream | 2 (3 and 2) | 0 (p 0.16) |
| 14 parties as logged: kills, deaths, median | 14, 0, 190.0 s | 14, 0, 191.6 s |
| their Onslaught, worst health: Elemental, Holy, Arms | 19, 40, 45 % | 37, 32, 39 % |
| their Maul, worst health: Elemental, Holy, Arms, Subtlety | 27, 20, 7, 54 % | 35, 23, 34, 53 % |
| 7 parties unarmed: kills, deaths, median | 7, 0, 416 s | 7, 1, 422 s |
| Spectral Slash hits | 0 | 0 |

The one death: the unarmed Rogue of nwa, 164 s, one Echoing Maul of 860k against 824k health, no scream in that fight.

## Not proved

- That deaths fall: 14 against 14 without a death either side, and the case comes in 2 of 110 earlier kills.
- The screams themselves, 2 of 6 against 0 of 8, are within chance; that the tank is no longer held is not.
- The external casts of the logs name no target in the rows used, so `buttons.txt` leaves them out.
  Forceful Slam and Fury have no row of their own in the table, and potions, healthstones and heals are not in it.
- Of a log only one +21 party has our five specializations; the Elemental column rests on 4 logs, Blood on 2.

## Open

A planned Earth Elemental (15 % more health) is refused even for a member that dies; it stood unused in every fight read. Not changed here.

## Gates

`tables/gates.txt`: the whole unit suite passes and tidy finds nothing new in the changed file. No unit test covers the changed function.
