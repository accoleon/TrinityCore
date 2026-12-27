# Salmon Pool, the immunity and Bonespike Slam in Den of Nalorakk

One wave: 16 parties of `set.stage` (keys fa to fq, no fe), Den of Nalorakk +21 from the entrance, 620 s each, on
revision 331182b8cc61. The branch then got one more change (0e53061373f1, the last section but one). **No party has played that
revision**: it is built, booted and unit tested only. The archives compared are i1903wv (`wv`), i1903wd (`wd`) and `vq1`, `vq2`.

## Result of the wave

| check | wave | i1903wv | p |
|---|---|---|---|
| keys with a pool use broken by the pack | 0 of 16 (32 uses, all landed) | 2 of 16 | 0.48 |
| The Hoardmonger's start, median | 253.4 s | 270.5 s | 0.01 |
| his kill, median | 473.2 s | 496.5 s | 0.01 |
| keys with a death | 1 of 16 | 3 of 16 | 0.60 |
| deaths to Bonespike Slam 1235129 | 1 | - | - |

The slam check asks for no death to it, so the acceptance is not met. Neither the broken uses nor the deaths differ from i1903wv beyond
chance; the earlier start and kill do.

The server did not stall: the longest world tick in `tick.txt`'s 110 samples is 80 ms, at a host load of up to 87.

## 1. The pool use

Both of i1903wv's broken uses come from the rule not being asked, or from its walking time.
- fn: the tank still fought the last creatures (192.4 s), the rule was not asked in combat, and the pack was opened in that tick.
- fi: the rule let the tank go at 197.3 s, when the member had about 52 yd left at 8 yd/s, which fitted. A patrol (Spirit of Hunger 245855, spawn
  11000593) held him at 202.5 s and the way lane led him back about 90 yd, so the use began at 220.6 s with the tank walking on. A
  momentary speed was only part of it.

The rule is now asked while the tank fights, counts what is left of the member's own walk at the lower of his speed now and his steady speed, and
holds again when the member falls behind. In the wave `peace_holds` and `peace_over` each came once in every key; `peace_waits` and
`peace_walks_on` (the hold taken again after the release) never came, so that branch is not proved.

Another member, another pool, or the use before the pack: not measured. The logs (`../i1903wd-pools/tables/log-pools.txt`, 18 stays): one user, a
dealer or the healer; pool 458 in 15, 498 in 3; the tank drew the pack during 14 of 18. The players mostly use the other pool and draw during the
use. fl's boss began at 322.6 s, 28 s after the next latest; not explained.

## 2. The immunity

fq in i1903wv: Divine Shield 642 was ordered at 143.12 s while Holy Shock 20473 had the global cooldown. At 143.52 s the heal to full cast Lay
on Hands 633 on himself, which is off the global cooldown and puts Forbearance on him; the core then refuses 642, and the order expired at 144.42 s. The
refusal is read from the code and the timing; no row shows it. The i1903wv README's "none was in Forbearance" is wrong for this key.
His talent Light's Revocation 146956 allows 642 under Forbearance; the core refused it all the same. Log 24460440 shows 642 cast 1.6 s
after Lay on Hands on himself. `tables/log-lifesavers.txt` holds the six Holy Paladin logs.

In the wave nobody died with an ordered, ready defensive unfired. Two orders were held by the global cooldown, both 642: ff 146.7 s (fired after
0.49 s) and fh 138.7 s (issued 74 ms before the blow, expired after 0.41 s; he lived). The new rule wrote `immunity_first` three times, each
`too_late`; `waits` never came. The new branches are proved by unit tests only.

## 3. Bonespike Slam

88 slams. Nearest to his direction: 70 dealers, 15 healer, 3 nobody, 0 tank; the logs: 26 healer, 37 dealers, 0 tank of 63 (healer share p 0.003). Counting
only aims within 0.12 rad of one member: 32 dealers, 12 healer (p 0.16), 44 not attributed. The tank stood within 0.12 rad as well in 9.
At the cast's begin 152 of 264 dealer and 52 of 88 healer samples stood in the cone; at its landing 4 and 2, tank 0. One was struck.

`near` orders: 318, median walk 15 yd. Most are replaced before they are reached (8 landed). Healer 86, Arms 86, Elemental 82, Subtlety 64.

### The death: fg 338.56 s, Menvarfg (Arms Warrior), by The Hoardmonger's Bonespike Slam 1235129

Full health (1167651), struck for 1167651 with 264022 absorbed. In the last 6 s also Hearty Bellow 1235125 (4 hits, 449157) and Bonespiked 1235405
(3 hits, 262221). Healer 19 yd, tank 28 yd. Nothing stood ready: Die by the Sword 118038 in 53.7 s, Blessing of Sacrifice 65.7 s, Blessing of Protection
232.9 s, Lay on Hands 250.1 s.

`tables/wave1/fg-death.txt`: he pressed Charge at 334.55 s from 24 yd in front of the boss; in the same tick the slam began and he was ordered to a place 25.6 yd
north, across the front. The charge set him down beside the boss at 335.5 s. The place stayed his, and he walked about 36 yd through the cone the boss
faced, still 12 yd short when the slam landed. The place's test for a member that has strayed from it is only asked when a new place is
asked for; the place he already walked to was kept without it.

Now (0e53061373f1) a kept place is dropped when the member, his charge over, stands more than 2 yd further from it than it was when chosen, for a strike in front
or a cast area; he gets one from where he stands (row `spot_strayed`). A Charge or Shadowstep near the begin of a slam came 21 times in this
wave and 24 times in i1903wv.

## Checks on 0e53061373f1

Unit tests: 1920 cases passed. `tidy gate` against 84ec447d025: exit 0; `BotPullApproachOrders.cpp` ran out of time in the first run (`tidy.log`) and
passed in the second (`tidy-again.log`). `wow-sql-migration check`, `bot-state-teardown.py`: ok. Boot: 0 `Missing name`, 0 FATAL, 0 ASSERT.

## Not proved

- The change for the death, on a played key.
- `peace_waits`, `peace_walks_on` and `immunity_first` `waits`, and Divine Shield under Forbearance on the server.

## Files

`readers/` (each takes the unpacked archive), `tables/`, `set.stage`, `RAW-WINDOWS.md`.
