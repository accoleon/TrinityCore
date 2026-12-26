# The carried pack beside a pool, the party before Hearty Bellow, the tank's way through the mushrooms

Den of Nalorakk +21, route `log-22980036`, 16 parties at once (`set.stage`), from the entrance to second 620. The control is the 28 plays of `i1903vq-errands`.

**Verdict: fail.** One pool use of 32 first tries broke, The Hoardmonger begins later than the check allows, two healers died in his fight, and the
play of the change before Hearty Bellow is not valid. **The head (1791d1654d6) was not played**: the wave ran on 0a1180f4456, whose order before the
bellow kept its members from being thrown. `mplus-run` refused a second set on the used bots (`set2.stage` is prepared for it).

| check | result |
|---|---|
| no pool use broken by the opened pack | **fail**: 1 of 16 keys (eq); control 6 of 28 at the same pool, p 0.39: no difference shown |
| begin, median not later than 274.5 s | **fail**: 292.1 s (control 274.8, p 0.24). The first pack order comes at 219.3 s against 182.4 s: the 37 s are lost before the change acts. From that order to the begin 69 s, control 78 s |
| kill, median not later than 503.5 s | **fail**: 513.0 s (control 503.4, p 0.40) |
| everyone in the healer's reach after a bellow | **not valid** (below) |
| no death in his fight | **fail**: 2 of 16 keys, control 2 of 28, p 0.61 |
| offline plans for the mushrooms | vg's is taken; **not met in full**: at 7 yd/s 1 and at 6 yd/s 4 of 2613 moments leave one more (3 and 10 leave one less) |

## Server stalls

79 stalls counted per party in 16 of 16 keys, 1.1 to 2.1 s, all at seconds 30 to 67 of the keys; host load up to 85. In the minute at second 101 the server
made 769 world updates, in the one at second 353 2048; other minutes 3400 to 5800. Into them fall: the wipe of ek (54.6 to 71.3 s) and the deaths of eo (69.0, 72.9 s). The second pack
is gathered at 47 to 63 s (ed 101 s), control 32 to 44 s. ek is the key that begins at 541.9 s. Whether the stalls account for all of the late begin is not proved.

## 1. The pack and the pool

Logs (`tables/log-pools.txt`): tanks **do** draw the pack while a pool is fished (14 of 18 stays), so waiting for the end of the use is not retail. On this route the pack is struck a median of 15 s after the
trip to the near pool begins, mostly in its last seconds. The control's breaks are all at pool 11000498; pool 11000458, 66 to 120 yd off, never broke. Rotten Supplies 1297699 agrees with the logs (one player, 5.8 to 9.9 s after the creature joins); not changed.

The puller leaves the pack alone while its first blow (its walk and 6 s) would come before the use can end (walk and 18 s of channel), for pools within 60 yd of the pack's way.
In eq the bound of 25 s ran out before the user had reached the pool: opened at 235.6 s, use begun at 254 s, struck 4.5 s later. The bound is 45 s now; **not played**.

## 2. The mushrooms

Cause: the planner also took the tank as the last resort for a mushroom **off its way**. In vg its way was 375 and 367; 374 came first in the list, went to the tank, and 367 was lost.
The tank is now asked only for the next one of its way, and the way is chosen by what the others cannot reach, then by the number, then by the sooner end.

`readers/soak-replay`: old and new planner play on from each of 2613 recorded moments an order was given (five sets), members walking straight at a fixed speed. Simplified: no ground areas, one hit on the party, 3 % a tick.
Recorded speed: median 8.4 yd/s, first decile 6.3 (`tables/run-speed.txt`). At 8 yd/s both leave 5. vg's two moments leave 1 before and 0 now at 7 and 6 yd/s. The cause of the remaining cases is not found.

## 3. Hearty Bellow

Logs, 95 bellows: tank and damage dealers stand 6 and 7 yd from the healer as it lands and are thrown the same way; largest distance after it 23 yd (median), 32 of 377 beyond 40 yd, back in 2.0 s. Ours: the tank
stands opposite the healer and lands 52 yd from it; 147 of 400 beyond 40 yd, 2.6 s per bellow until all are back.

- Core: a bot's knockback ended at the end of the 0.1 s step in which it met the ground: 22 yd planned where 20 yd/s and 10 yd/s give 20.7. It ends at the ground now (planned median 20.7 in the wave). The logs' largest throw is 20.8 yd.
- Bots: during the cast a member that would land more than 28 yd from the healer's landing walks to the healer's side.
- **Error of the played build**: the order stayed open after the landing and stopped its member on its place, which ended the throw: the tank was thrown 0 yd (median). The figures of `tables/bellows-wave1.txt`
  (9 of 256 beyond 40 yd) come from that and prove nothing. The head closes the order with the cast and does not stop a thrown member; **not played**, and no unit test covers it.

## Deaths

`tables/deaths.txt`. In his fight: ei 472.5 s and en 425.3 s, both the Holy Paladin, Bonespike Slam 1235129 for 579414 and 941807, 12.7 and 7.8 s after a bellow, on top of 420144 and 397437 of Hearty Bellow. The control's 28 keys have one recorded slam hit, on the tank; the 14 keys of i1903vj have two on the healer, without this change (`readers/slam.py`).
The changed places before the bellow may have put the healer in the slam's way; this is open and the first thing to look at in the next play.

`tables/checks.txt`: unit tests, tidy, revision and SQL check of the head.
