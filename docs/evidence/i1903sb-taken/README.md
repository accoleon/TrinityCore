# The first gather of route log-24460440 at +20: why one in four parties wiped

Sixteen keys at +20 in parallel (`set.stage`): fourteen of route `log-24460440` to the end of the first gather, two of route `blood` to about second 296.
The wave ran on `fe47333cf001`. The commit after it (`aa6aec6b7244`) holds four more rules found in this wave; they have unit cases and have not been played.
The reference is the log of the same party, `mRtZ2KHjbBfwyDXF#18`; the older keys are those of i1903rt, i1903rl, i1903rm, i1903rj.

## What separates wiped from clean keys

- Not the damage taken: to second 100 the log takes more than either (tank 74.1 M, clean 65.6 M, wiped 71.0 M).
- The Spirit of Hunger's third Feast of Misery, about 62 s after it engages. In 25 older keys: 11 saw it, 5 of them wiped; of the 14 without it one wiped (i1903rm 6).
  In this wave three saw it (2, 8, 16) and one of them wiped (16). In the log the Spirit dies after 52 s.
- The Earthwhisper Tender the tank draws last stands 40 to 70 yd from the stand, out of area damage and interrupts, and heals the pack with Healing Breeze.
  Older keys: still away at second 50 in 7 of the 11 slow keys and 3 of the 14 fast ones. This wave (`tables/tender.txt`): the wiped key and one of the two other slow ones are
  among the four it reached last (63 to 87 s). Key 8 is the exception: at the stack at 57.5 s, and the Spirit still lived 81 s.
- In the log the tank walks up to the Tender, interrupts it at 35.9 s and it follows from 37.3 s.

## Why it stays away

- The whole party's melee interrupts stay on the summoner, and no ranged member was sent while a summoner was struck. Changed before the wave: a ranged member up to 30 yd away goes. Four of fourteen keys used it.
- A caster over 50 yd from the tank got nobody (keys 2, 16). Changed after the wave: for a ranged member the place it interrupts from counts.
- An interrupt held for a cast that has not begun was refused to the cast that same caster began instead. In the wiped key the Rogue stood beside the Tender from 54.7 to 62.3 s,
  held for an Earth Bolt, while two Healing Breezes ran out (`conflict`). 9 such refusals in this wave, 22 in the four older ones (`tables/held.txt`). Changed after the wave.

## The wait for creatures behind (`trail_wait`)

The rule tested a straight run to where the tank's walk ends; a creature runs at where the tank is. In eleven older keys without the wait no follower came within 23 yd of the creature the rule named
and none of its kind joined (`tables/followers.txt`). The run is now followed step by step. In the wave the rule then named the next creature (11000528), which the run only brushes
for 1 to 2 s, and still waited 3.3 s in 13 of 14 keys. After the wave: it waits only for 3 s or more within the strikes' reach (`readers/simchase.py`).

## Blessing of Sacrifice

- i1903rt: 7 of 30 presses kept a member from 0 health within 12 s, by the health it lost (the healer's answer held equal, so an upper bound). It now goes out when the fall is at most 1.5 s away.
- This wave: 9 of 14. The rate is 0.227 a minute, the logs' 0.106 to 0.188 (first gathers of six logs: one press in 9.7 minutes). Eight presses were on the tank, seven of them at 82 % health or more,
  because the relief rule names a fall in one second. After the wave it waits there for 70 % health.

## The check

| | asked | wave |
|---|---|---|
| wipes | 0 of 14 | 1 of 14 |
| keys without a death | 13 | 13 |
| gather dead by 144 s | all | 11 of 14 (146.8, 145.5, the wiped key) |
| damage taken of the log's, clean keys | 0.75 to 1.33 | total 0.98, tank 1.03, dealers 0.88, healer 0.66 |
| stand begins (log 40.8 s) | by 41.8 s | median 42.5 s, 37.2 to 47.3 |
| creatures joined from outside the pull | at most 1 of 14 | 0 |
| Blessing of Sacrifice a minute | 0.75 to 1.33 of the logs' | 0.227: 1.5 of their mean |

One wipe in 14 against 3 in 10 before is not proof of a change by itself. `blood` ran clean twice (dead at 81.5 and 77.9 s).
Deaths in the gather, all in key 16, nothing ready at any: Warlock 106.7 s, tank 118.3 s, healer 118.3 s, Rogue 120.0 s, Mage 128.9 s (`tables/wave.txt`).
The single deaths after second 160 came as the parties were being logged out.

## Open

- The Warlock of key 16 fell from 87 to 0 % between 102 and 107 s under Razor Dive while the healer, at full health, healed the tank; i1903rm 6 lost its Warlock the same way.
- Key 8's long Spirit with the Tender at the stack.
- The healer takes a third less than in the log.
- A Warlock's pet interrupt is not used here; i1903rx has that change.
- Ranged escorts are held up by Rotten Ground late in the fight (key 2: 20 s for a 20 yd walk).
