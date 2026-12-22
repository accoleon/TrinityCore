# i1903gs: why the dealers deal less at the first gather of Den of Nalorakk +24 (item 1903)

Ours: `party-run-1.sqlite` run 50, build 1f42f23b415, six +24 parties (five have a stand of 10 creatures; uf wiped before one).
Reference: 26582959 (+24); it is the only stored run from +20 up with a Feral, an Outlaw and a Brewmaster, so those three are one player each.
Arms has five references. A stand is the merged seconds in which the party strikes 10 or more creatures. Pressed casts only, by the same
rule on both sides (`common.py`, `pressed`). "Clean" is the stand's start to the second member's death, at most 70 s.

## 1. Factors (`factors.txt`), ours / the +24 reference

| spec | window | damage/s | living | in reach | casts/s | hits a cast | damage a hit | largest |
|---|---|---|---|---|---|---|---|---|
| Arms | first 34 s | .88 | 1.0 | 1.0 | .86 | 1.0 | 1.0 | casts |
| Arms | all stands | .87 | .85 | .94 | .97 | .89 | 1.26 | living |
| Feral | first 34 s | .70 | 1.0 | 1.0 | .91 | .72 | .95 | hits a cast |
| Feral | all stands | .47 | .85 | .88 | 1.00 | .71 | .88 | hits a cast |
| Outlaw | first 34 s | .62 | 1.0 | .94 | .92 | .86 | .83 | damage a hit, then hits a cast |
| Outlaw | all stands | .60 | .87 | .87 | .93 | .82 | 1.03 | hits a cast |
| Brewmaster | first 34 s / all | .90 / 1.00 | | | | | | none |

The known "39 against 47 casts a minute" counts dead and out-of-reach seconds and the time after a wipe. In a living second in reach the
pressed casts are .93 to 1.00 of the reference.

What the missing hits are (`abil.txt`): Feral Rip ticks, Rampant Ferocity and Bites (the Rip range fix of i1903fy, in this base but not in
run 50), Bear Form, Cat Form and Soothe presses. Outlaw Blade Flurry copies (382k of the 629k missing), because it swings less.

Outlaw damage a hit (`crit.txt`, `oucrit.txt`, `oubuff.txt`, `jack.txt`): 43% critical strikes against 58%. The reference had Jackpot
1214937 (+10 points) for 37 of the first 40 s, ours 2 s. The reference holds Loaded Dice when it rolls at 29.3 s, with no cast in the
log that gave it, so it most likely pressed Adrenaline Rush before inserting the key. Loaded Dice lasts 45 s and our stands form about 45 s after
the insertion, so the trick does not carry to our timing. Even with Loaded Dice, Jackpot falls on about one roll in six
(56/28/12/4 raised one level): this part is mostly the reference's luck. Nothing was changed for it. The other 5 points are open
(i1903ei names 318 Critical Strike on the logged sheet that no item explains).

## 2. Idle time (`clean.txt`), clean seconds of a living dealer

| | Arms 247 s | Feral 283 s | Outlaw 253 s |
|---|---|---|---|
| walking out of an area, target out of reach | 23.7 | 9.7 | 34.7 |
| walking out of an area, target in reach | 3.4 | 5.7 | 1.0 |
| walk to a new target / target away | 2.1 | 3.9 | 5.8 |
| no Energy or Rage | - | 2.9 | - |
| Bear Form, Cat Form | - | 24.3 | - |
| Soothe | - | 9.6 | - |
| battle resurrection, Remove Corruption, Mark of the Wild | - | 10 | - |
| next to a cooldown press (Preparation's own 1.0 s, Avatar, Incarnation) | 2.7 | 3.0 | 5.3 |
| not explained by a row (for Arms partly target out of reach: a refusal is logged once) | 13.5 | 4.2 | 0.3 |

The reference has almost no gap over 1.5 s. Chain waits, opener rules, stop orders and crowd control are not visible causes inside a stand.
The areas are nearly all Rotten Ground 1297701: about 27 s Arms, 15 s Feral, 36 s Outlaw. The pool's timing and its choice of
target are i1903gl's part; the reach and the walk are fixed here. Bear Form is pressed before real hits (`bear.txt`) and is left alone.

## 3. Causes and fixes

| cause | where | fix |
|---|---|---|
| The two hands of a player push each other 200 ms apart, so at high haste the 1.8 s off hand locks to the 2.6 s main hand: 1% of our swings lie 0.02-0.19 s apart, 32% of the reference's (`swing.txt`, `lock.txt`) | `Unit.cpp` `DoMeleeAttackIfReady` | the push stays for creatures only |
| A dealer whose target is out of reach stands beside the pack and neither swings nor casts (the tank within 8 yd in 26 of 40 s Outlaw, 11 of 23 Arms, 6.5 of 9 Feral) | `BotAIFacing.cpp` `ReachTarget`, `BotRotationMgrDsl.cpp`, `Unit.cpp` | swings and casts go to an enemy in reach that the tank or the bot holds; the target and the walk stay |
| The Feral gives global cooldowns to Soothe on Mother's Wrath; the reference uses the Rogue's Shiv | `_kits/soothe_enrage_yield.dsl`, gate `party_knows` | at three enemies and more Soothe is left to a member who knows Shiv |
| An escape from an area trigger ends as soon as the bot is over the edge: 42-59% of the escapes last under 0.15 s and the next begins within a second. The release margin was never applied, because the candidate list drops an area trigger the bot is not inside | `BotAIHazard.cpp` `UpdateCombatHazardAvoidance` | the effect being left stays a candidate until the bot is outside the release margin |
| Rotten Ground strikes at 5.5 yd; in 24 references 90% of 560 ticks fall within 4.0 yd (`pool.txt`) | world row of area trigger 43133 (the core adds the player's 1.5 yd reach) | shape 2.5 yd, SQL `2026_12_21_25` |

## 4. Cooldowns (`cds.txt`), seconds after the stand forms

| | ours | reference |
|---|---|---|
| Bloodlust | 4.9-8.1 (run 50), on 11-16 creatures; 13.0 and 10.2 in the checks | 4.7-11.3, on about 17 |
| Avatar / Bladestorm | 3.2-13.3 / 4.6-9.9 | 4.7-9.7 / 7.4-11.2 |
| Tiger's Fury, Incarnation | 3.1-7.0 | 10.0 |
| Adrenaline Rush / Killing Spree | 4.1-7.6 / 4.3-7.9 | 6.9 / 7.3 |
| damage potion | 0.2-6.1, 2-5 s before the major cooldown | with the major cooldown (Arms 1.3-8.3) |

Our cooldowns are not late, and strike about 15 creatures against 17. They do not explain the gap.

## 5. Projection (`proj.txt`), clean seconds, thousand damage a second

Not a measurement: the ranges come from the stated assumptions in `proj.py`. Tuning stands ua, ub, uc; judging stands ud, ue.

| | tuning | judging |
|---|---|---|
| Arms (reach target) | +18 to +32 | +46 to +83 |
| Feral (reach target, Soothe) | +44 to +76 | +53 to +90 |
| Outlaw (reach target, off hand) | +45 to +86 | +62 to +116 |
| party | +107 to +194 | +161 to +289 |

That is 0.1 to 0.3M of a gap of 1.5 to 4M a second. The rest is living time, the Feral's Rip (i1903fy), the gather's size (i1903gp)
and the reference's Jackpot. No damage is claimed for the escape margin and the pool's reach: their gain is fewer ticks.

## Short checks, one party each, to the end of the first stand (`esc3.txt`, `outreach.txt`, `swing.txt`, `chk1.txt` to `chk3.txt`)

| | run 50 | check 1 (without the escape margin) | check 3 (all fixes) |
|---|---|---|---|
| escapes a minute Arms / Feral / Outlaw | 24 / 29 / 28 | 40 / 57 / 69 | 17 / 21 / 15 |
| of them under 0.15 s | .42 / .59 / .53 | .66 / .73 / .79 | 0 / 0 / .06 |
| share of time in an escape | .17 / .15 / .17 | .19 / .19 / .21 | .18 / .22 / .12 |
| pool ticks a minute | 2.1 / 1.5 / 3.6 | 2.6 / 3.4 / 6.9 | .9 / 1.7 / 0 |
| all gaps, s a minute | 9.7 / 7.0 / 9.9 | 6.3 / 6.4 / 8.1 | 4.5 / 4.8 / 4.3 |
| swings 0.02-0.19 s apart, Outlaw | .01 | .23 | .23 |
| dealer damage a second, 70 s | | 1521k / 1368k / 1141k | 1434k / 1095k / 1024k |

Check 2 (all fixes) wiped 17 s into its stand and gives no dealer figures. Its tank died to melee swings with no pool tick and
1.9 s of escapes (`tdeath.txt`), without Invoke Niuzao or Celestial Infusion pressed. One of the six parties of run 50 wiped early too, so
one wipe in two parties neither clears nor blames the escape margin: the next party run has to show it.
Damage in the checks is one party each and shows no gain or loss. The share of time spent in escapes did not fall.

## What the next party run should show

- Rotten Ground escapes under 0.15 s: under 10% (was 42-59%); ticks a minute of a dealer below run 50's 1.5-3.6 (`esc3.py`).
- Dealer gaps in the clean window at 4 to 6 s a minute (was 7 to 10) (`outreach.py`); `Combat.target.reach` rows for all three dealers.
- Outlaw consecutive swings 0.02-0.19 s apart: .2 and more (`swing2.py`).
- Soothe by the Feral at three and more enemies: 0 while the Rogue lives.
- Tank deaths in the first 20 s of a stand not above one party in six (`tdeath.py`). If they are, look first at the tank's escapes with the margin.

## Running the readers

They read pickles in `/tmp/gs`: `extract_all.py ARCHIVE RUN all24.pkl` and `uv run --with click --with zstandard python3 ref_all.py refa.pkl`.
`pool.py` needs the same `uv run`. `checks.txt` holds the static checks and the offline tests.
