# Item 768 rerun at b9502c348b (slice-i768) - timestamps UTC

Party Halsey (warrior, tank), Fanley (paladin, healer), Kevyn, Phillip, Yves; `./stack.sh party`,
`Bot.Dungeon.QueueWithoutPlayer = 1`, `Bot.Dungeon.DungeonId = 12`, Stockade map 34. Runs 0001-0005
each stood down on the wipe policy (Bot.Dungeon.WipeMaxRecoveries = 2) after 80-95 s; each re-queue is a
new instance, so the marks below are read inside one run.

## (A) covered healer peel while a Skull is held
`grep -cE "Bot 'Halsey' assists '.*': attacking '.*' \(entry [0-9]+\) - it is attacking the party healer$"` = 6 (prior run 0).
Run Party-0-000000000005, first pull:

    04:31:16 Bot 'Halsey' marks 'Rowdy Troublemaker' (entry 46375) with Skull
    04:31:17 Bot 'Halsey' assists 'Kevyn': attacking 'Petty Criminal' (entry 46382) - it is attacking a party member and no tank holds it yet
    04:31:20 Bot 'Halsey' assists 'Fanley': attacking 'Petty Criminal' (entry 46382) - it is attacking the party healer and no tank holds it yet
    04:31:21 Bot 'Halsey' assists 'Fanley': attacking 'Rowdy Troublemaker' (entry 46375) - it is attacking the party healer

Every covered-peel line names a creature of the Skull's name (04:29:51 Rowdy after a 04:29:48 Rowdy
Skull; 04:30:42 Vicious Thug after 04:30:13; 04:31:21 Rowdy after 04:31:16); the lines carry no GUID,
so whether it is the Skull unit cannot be read. The tank leaving its Skull for a healer attacker is
shown by the uncovered line at 04:31:20.

## (B) GM pre-pull Skull is never moved by the tank
First try voided: GM mark 04:26:38 in run 0001, which stood down on its wipe policy at 04:26:46.
Second try, run 0005:

    04:31:27 GM mark: group of 'Fanley': Skull mark set on 'Shifty Thief' (entry 46381, spawn 375751)
    04:31:27 Bot 'Yves' assists 'Halsey': attacking 'Shifty Thief' (entry 46381) - it carries the party's Skull mark
    04:31:27 Bot 'Phillip' / 'Kevyn' / 'Fanley' (same line)
    (no `Bot 'Halsey' marks` line)
    04:32:01 Bot 'Kevyn' killed 'Shifty Thief' (entry 46381) in the dungeon run - kill 3 of the run
    04:32:01 Bot 'Halsey' marks 'Petty Criminal' (entry 46382) with Skull

Gap GM mark -> kill: 34 s.

## Cross

    04:32:14 GM mark: group of 'Fanley': Cross mark set on 'Shifty Thief' (entry 46381, spawn 375750)
    04:32:23 Bot 'Phillip' assists 'Phillip': attacking 'Shifty Thief' (entry 46381) - it carries the party's Cross mark
    04:32:23 Bot 'Kevyn' / 'Fanley' (same line)

## Oscillation
`python3 -I docs/evidence/i768-marks/oscillation.py <archived Bots.log> 10` (a switch away from a target
that has a `killed` line since the bot picked it ends the chain; `--names-only` counts it: 17):

    Halsey: 3 switches Petty Criminal(46382) / Rowdy Troublemaker(46375) from 04:28:36 to 04:28:43
    Halsey: 3 switches Petty Criminal(46382) / Vicious Thug(46379) from 04:30:14 to 04:30:19
    Halsey: 3 switches Riverpaw Poacher(46250) / Rowdy Troublemaker(46375) from 04:30:38 to 04:30:39
    Halsey: 3 switches Petty Criminal(46382) / Rowdy Troublemaker(46375) from 04:31:16 to 04:31:21
    Halsey: 3 switches Rowdy Troublemaker(46375) / Vicious Thug(46379) from 04:32:40 to 04:32:44
    oscillations (>2 switches between the same two targets within 10 s): 5
    switches per bot: Fanley 44, Halsey 69, Kevyn 55, Phillip 55, Yves 46

Non-tanks: none (their 7 name-level runs each break at a `killed` line of the target they left: a Skull or anchor victim dies and the next same-named
unit taking the Skull). Halsey: 5, all on the tank's coverage sweep and peel order (`ResolvePartyAssistTarget`
uncovered step, `UpdatePartyAssist` betterCoverage / peelPriority); one of the five switches is the tank's
mark step (04:28:42 `it carries the party's Skull mark`). 04:30:38-39 is a same-second flip
Rowdy (attacking Yves) <-> Riverpaw Poacher (attacking Phillip) with no mark involved.

## Health
0 Crash / SIGSEGV / ASSERTION in Server.log; ERROR kinds equal the stack's first boot and the prior run's
(VMAP Parhelion Plaza, Perks program activity, spell-script validation: boot noise).
