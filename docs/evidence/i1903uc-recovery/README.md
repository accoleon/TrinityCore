# The bleeding member after a pull, the raise in strikes, the released member (item 1903)

One wave of fourteen `blood` parties at +21 on d9cf7227ad31: ea to eg from the entrance, fa to fg before Loa Speaker Nanea, cut at 540 s of each clock.
The head 023521167f3 adds the mount rule found in that wave; it is built and unit-tested and **no key was played on it**. Acceptance: fail.

## Causes (i1903tl's keys na and nd)

- na: the fight ended at 174.0 s and the Paladin cast its mount 130092 (samples 174.3 to 175.3 s), then rode and walked after the tank to 179.7 s; its first heal
  came at 179.8 s, standing. Its out-of-combat row is Flash of Light, which a mounted player cannot cast. All planners of defensives and externals
  asked for a member in combat, so Blessing of Sacrifice was planned for nobody. No drink was involved. A dead caster still in the world is counted by
  the forecast; one that has left the map was not.
- nd: the strikes were Volatile Flames on the whole party (all five were struck in the same pulses), no ground. Raise Ally raised the Rogue with 20 percent
  of its health (181728 of 908640) between two pulses. The second raise, Intercession, was refused with result 132 (SPELL_FAILED_TARGET_AURASTATE), and the planner
  never asked a raiser again that had failed once on a death. After 45 s the release rule for a keystone fight applied, during Nanea's fight and not after her
  death, with a 55 s way back. **Open: which aura caused 132.** The spell excludes 160029 (Resurrecting); nothing in the core or the world database was found that applies it.

## Changes

- `BotAftercare`: out of combat the healer stands, dismounts, does not mount, and heals the member its effects leave the least; the planners of
  defensives and externals plan for a member those effects leave 20 percent or less.
- A raised member waits up to 25 s while what members near it lose in 2 s outweighs the health it stands up with.
- A raiser that failed on a death is asked again after 5 s. A corpse of a keystone fight whose way back is over 30 s waits for a living carrier (180 s) and is
  released after 30 s only where none lives. Four assertions of `tests/game/BotRecoveryRules.cpp` held the older release and were changed with the rule.

## The wave (`tables/recovery.txt`, `tables/deaths.txt`, `tables/kill.txt`)

- Periodic effect after the member's fight, below 80 percent: 7 cases (3 of Razor Dive 1238439, 3 of 1246957, 1 of 1234846), 6 with a heal within 1.2 s, one late: ea 444.6 s, the
  tank at 70 percent, 5.7 s. There 615 heals were refused with result 88 (SPELL_FAILED_NOT_MOUNTED): the mount rule comes from this. The reader takes one case a
  member in 5 s and counts any heal on the member, its own too.
- Two deaths, both in a fight, none out of combat: fd 145.3 s (Volatile Flames, after the staged loss) and ef 242.4 s (Arms Warrior, Earth Bolt of Earthwhisper Tender, 44 yd from the
  tank; Blessing of Sacrifice ready and refused for line of sight). Both were raised (7.8 s and 4.9 s) and lived. No release.
- **The staged second deaths did not happen.** `bots hurt` leaves its target alive (13 commands, one death, by a boss strike on the weakened Rogue), and the first version of `kill.py` matched no name, so fa and fb were struck
  late. 0 of 7 parties had the case, so the return of a member, the 60 s to Nalorakk and the wait in strikes are unproven in play.
- World update from the first key: `tables/tick.txt`.

## The logs (`tables/logdeaths.txt`)

`readers/logdeaths.py` reads the seconds from a death to the player's next cast in the cached pages: 59 first deaths (10 raised, median 7.4 s; 49 without a seen
raise, median 6.4 s, p90 51 s), 6 later ones (longest 32 s). Pages hold different event types and the reports are not only of this dungeon, so a raise may be missing
from "other". A release is not marked in them: the rule for long ways follows from the way's length and the task, not from a log.
