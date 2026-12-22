# The Feral in the first gather at +24 (i1903hi)

Base `slice/i1903hc` (e0c2e4f2f53). Reference: 26582959 (Warcraft Logs Rq8vjW6TXLaMwYPA fight 1), first stand at 31.0 s, window 0-40 s after the stand.
Ours, read offline: party run 3 (i1903gv run 2, 5 parties with a stand; without i1903gs's fixes), i1903hc's three waves (6 parties each), i1903gz's
stacked pack (run 10). Then one build and one wave of six +24 parties (bound 8).

## Result

| medians | creatures struck | damage, M/s | share of the reference | share after scaling to our creatures |
|---|---|---|---|---|
| reference | 14.3 | 2.24 | | |
| party run 3 (5) | 8.6 | 1.19 | .53 | .82 |
| i1903hc wave 1 (6), base | 5.9 | 1.05 | .47 | 1.00 |
| this build (6) | 6.7 | 1.18 | .53 | 1.02 |
| stacked pack, i1903gz, older base (5; a sixth Feral was on an errand) | 14.9 | 1.75 | .78 | .75 |

The scaling is creatures^0.863, i1903fy's fit over the logged Ferals. **The gap in the first gather is mostly the number of creatures**, and that is not
closed here. The build removes three losses that are the Feral's own; at 6-7 creatures its damage was already the reference's at that count, and a
wave of six does not separate 1.02 from 1.00. Tables: `time-base.txt`, `time-wave.txt`, `time-stacked-base.txt`, `spells.txt`.

## The four questions

1. **Cast order and conditions.** Both windows hold Tiger's Fury, Incarnation, Voracious Heart of Ula'tek, Potion of Recklessness, Frantic Frenzy, Bloodlust and
   a second Tiger's Fury at +31 to +37 s; neither holds Convoke. Energy is near its cap on both sides. The conditions differ in haste only: the reference
   takes Bloodlust at +3.3 and Incarnation at +5.0; ours takes Incarnation at +0.1 to +6.1, a median 2-3 s before Bloodlust.
   Reference: four Rakes, cooldowns +5.0, Primal Wrath +5.4, Frantic Frenzy +6.4, then finishers alternating with Swipes.
2. **Half the Bites and Swipes.** The premise of an equal count of global cooldowns does not hold in this window: the reference has 21 finishers + 17
   builders and no gap, party run 3 a median 15 + 14 and 5.4 s of gaps. Finishers per builder are equal (1.24, 1.2). Losses found:
   - Area spells refused by "only the tank opens" for a creature nobody had pulled 12-16 yd away (Earthwhisper Tender 241814): the circle was widened by 5 yd
     for spells that strike at once, and Ravage's cone counted as a full circle. At 5 combo points no row was left and the Feral stood idle: mean 1.4, 1.6, 0.5
     and 2.6 s of 40 (party run 3, i1903hc's waves), up to 8 s in one party.
   - Swipes that struck nobody: 18 of 127, Primal Wraths 4 of 95, both counted by the enemies round the target and not round the druid.
   - Escapes from Rotten Ground: 1.2 to 3.7 s of 40, the largest loss left. Not changed here.
3. **Rip.** Ticks per creature-second .87 against .95, tick spacing right for the haste, Apex Predator's Craving per tick .0186 against .020. No fault found.
4. **Frantic Frenzy and Dreadful Wound.** Five strikes on nearly every target and a bleed that ends 5.15-5.23 s after the last strike (log 5.16); 219 against
   81 hits is target count and haste. Dreadful Wound ticks 3.1 times per Ravage hit against 3.4. No fault found.

Also found: the reference's Rake strikes two creatures directly (134 of 168 Rakes; the others had one creature near), ours one.
Rake against Swipe: 24 logged Ferals press Swipe two to one, but a Rake deals 1.3-2.9 times a Swipe at every count (`builders.txt`) and SimulationCraft lists
a refreshable Rake first with Double-Clawed Rake, so the order is not changed.

**At the reference's count** (stacked pack): damage per hit is .86-1.16 of the reference's for the main spells; the loss is casts, 14.5 + 8 against 21 + 17, to
form changes (4), Remove Corruption (2), Soothe (2) and 6.1 s of gaps (3.1 s of them Rotten Ground). Form changes for survival are i1903hh's.
The stage tools cannot place creatures: a stacked pack needs hand-written world rows. So this build has no measurement at 14 creatures.

## Changes

- `BotAreaReach.h`, `BotDungeonMgr::AreaStrikesAtOnce`: an area that strikes in the tick it is cast is widened by 1 yd; one with a cast time, projectile,
  area trigger, periodic trigger or script area keeps 5. A front cone spares what it cannot hold while its target is in it. This gate serves **every** spec.
- Ferocious Bite and Ravage with Rampant Ferocity 391709 are tested for its 8 yd round the target, which no effect shows.
- Rake 1822 with Double-Clawed Rake 391700 strikes the second creature directly (logs, SimulationCraft); the stealth stun stays on the target.
- A Swipe 106785 that strikes nobody gives no combo point (Rq8vjW6TXLaMwYPA#1: 221 of 221 with a hit give one, the one without gives none).
- `103_feral.dsl`: see the merge note.

## Wave (`wave.sh ka kb kc kd ke kf`, `gaps-wave.txt`, `empty-wave.txt`)

| | base | this build |
|---|---|---|
| seconds idle for a refused area, mean of 40 | 1.42, 1.56, 0.48, 2.55 | 0 |
| Feral areas refused, key to 85 s | 7 (party run 3), 8 (i1903hc wave 1), 13 (its wave 3) | 0; 32 of the party's 40 left are Bladestorm, which lasts |
| Swipes that struck nobody | 18 of 127 | 0 of 34 |
| Primal Wraths that struck nobody | 4 of 95 | 1 of 34 |
| Rakes that struck two | 0 of 217 | 141 of 155 |
| `pull.area_hit` rows, key to 85 s | 0 | 0 |
| deaths to 60 s after the stand | | 0 in 6 parties |

Stands at 30.0, 33.3, 30.4, 30.2, 31.8, 38.6 s. The second build was not needed.

## Checks

| check | result |
|---|---|
| build, boot | `running revision ok: i1903hi runs 1073b9692540` |
| `Missing name`, FATAL, ASSERT | 0, 0, 0 |
| offline tests | 748336 assertions in 658 cases pass (`tests/game/BotAreaReach.cpp` is new) |
| `dslcheck.py`, `--check-engine`, `--verify-migrations` | pass |
| `compile_dsl.py --check-spells` | 13 `no-owner`, as on the base |
| `wow-sql-migration check --stack i1903hi` | ok, 0 pending |
| `bot-state-teardown.py`, `bot-event-log-schema.py` `--ref slice/i1903hi` | 0 findings, ok |

## What the next party run must show

- No Feral `pull.open_refused` followed by an idle Feral at 5 combo points; no more `pull.area_hit` rows than the base (4 in party run 3, all Brewmaster 450763).
- Two creatures struck by nearly every Rake in a pack; no Swipe that strikes nobody.
- The Feral's share compared after scaling to the creatures struck: about 1.0 at 6-7. At 12 or more creatures this build is unmeasured.

## Merge note

Rotation rows changed, `103_feral.dsl` only: Primal Wrath 285381 (two living enemies near the druid), Swipe 213764 (two enemies within 8 yd of the druid), two new
rows after Ferocious Bite (at 5 combo points and 60 Energy with every finisher refused: Rip 1079, else Shred 5221). `2026_12_18_01_characters_bot_rotation_generated.sql`
is regenerated: after a merge with i1903hj run `compile_dsl.py --migration` again and do not merge the file by hand. No Arms or Outlaw row is touched, but
the shared area gate also lets Arms and Brewmaster cast areas it refused before. No new `Bot.*` key.
