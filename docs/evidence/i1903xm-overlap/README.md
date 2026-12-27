# Razor Dive and Feast of Misery on one member: what was spent before it

Den of Nalorakk +21, route `log-22980036`, entrance to the second gather's end. 28 parties at once (`round.stage`), build `43215042101`, from `d6b88696c75`.

**Verdict: fail.** No death to the Dive or the Feast, one death in all (tank, melee), but the stretch took 179.2 s where i1903wn took 167.5 s, with 6 % less party damage. The cause of that is not known.
i1903wn, without this change, had no death in the same 28 plays either: the wave does not show that the change prevents deaths.

| check | this set | i1903wn (rounds 1, 2) | i1903xf | result |
|---|---|---|---|---|
| deaths to Dive or Feast | 0 of 28 keys | 0 of 28 | 2 of 14 (p 0.11) | pass |
| deaths in all | 1 | 0 | 2 | pass |
| overlaps that take the member under 25 % | 4 of 126 | 4 of 114 | 6 of 64 (p 0.09) | lower than i1903xf's, not significant |
| falls under 25 % for 1 s, a key (no tank) | 0.07 | 0.00 | 0.21 (p 0.44) | same |
| overlap seconds with no cover | 26 of 357 | 50 of 351 | 28 of 178 | the logs' share by seconds is not read; by overlaps 11 of 22 in the logs, 11 of 126 here |
| landed in a defensive's first 8 s, mean | 61 % of health | 60 % | 60 % (p 0.96) | pass |
| first pull to the second gather's end, median | 179.2 s | 167.5 s (p < 0.001) | 167.5 s (p 0.003) | **fail** |
| party damage | 2.84 M/s | 3.03 M/s (p < 0.001) | 3.04 M/s (p 0.001) | **fail** |

`tables/check.txt`, `tables/overlaps.txt`, `tables/phases.txt`. i1903wy, also without this change, took 177.6 s.

## The logs (`tables/logs.txt`)

Seven logs, six with overlaps: 22 on members other than the tank, median lowest health 53 %, none under 25 %. 11 had a defensive or an external up. The Elemental Shaman of the +21 log pressed Astral Shift
0.1 s and 2.1 s after two overlaps began and took Blessing of Sacrifice 0.5 s into the third. Casts 13 s before to 4 s after are listed, not the full 10 s after; stuns, kicks, sight and the short bleeds of 26968381 were not read.

## Cause 1: a defensive pressed for a loss that was over

kelc 131.3 s: Astral Shift 108271 went up on the last tick of a Dive. The timeline expected 5.4 % over 8 s; `WithFelt` carried the 67.9 % just lost forward and made it 188 %. Nothing landed. It was over when both ran at 142 s.
Over four older sets (`tables/felt-older-sets.txt`) 194 presses rested on the past loss with less than 25 % expected; under 25 % landed after 142 of them.
Now the part of the loss whose source is over (the aura that dealt it ticks no more, its creature is dead) does not go on. Such presses a key: 0.29 here (8 in 28), 0.76 in i1903wn (32 in 42).

## Cause 2: Blessing of Sacrifice handed over before the healer's own overlap

230 gifts in four sets: the healer fell under 30 % in the 12 s after 18 of them. `RedirectFells` read the healer's lowest projected point of the next 6 s and what the redirect saved in it.
Now it takes the healer's whole expected loss of 8 s and the redirect's share of all that is expected at the member. On past data a rule of this form (share 0.3, floor 10 %) refuses 125 gifts, 16 of the 18 among them (`tables/redirect-rule.txt`):
109 refused gifts had not hurt the healer. In the wave 0.71 gifts a key against 0.75. By another count, over 420 s, 3 of 21 healers still fell under 30 % (`tables/redirect.txt`).

## The death

Morvikzh, Blood tank, 58.2 s: swings of 662k, 193k and 1016k at one instant from 1646k health. Vampiric Blood 55233 ended 50.8 s and was on cooldown, Icebound Fortitude 48792 ended 38.1 s, Anti-Magic Shell 48707 44.0 s.
A second one (Menvarzg, 243.3 s, 1241214) lies after its second gather.

## Not done, not proved

- No schedule of defensives over a whole gather from the creatures' cast timers, and no new party answer to a death within 3 s. Of 49 older overlaps under 35 %, 21 had a long defensive pressed before on damage that did land:
  only a schedule could move those (`tables/before-low-overlaps.txt`).
- The longer time: 28 parties on one server against 14 a round is one difference, the build is the other. The base build under this same stage would tell them apart. The world tick was not recorded.
- Distances to healer and tank and Forbearance at the death were not read.
