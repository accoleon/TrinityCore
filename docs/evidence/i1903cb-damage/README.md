# Party damage in the second gather and on The Hoardmonger against the +24 logs

Three waves of eight +24 parties, stopped 470 to 481 s after the key's start and measured to 450 s.

| set | build | what it adds |
|---|---|---|
| cb1 | `bb37bd2d364` | Primal elementals stand and cast in reach; major cooldowns weighed by their owner's area damage; Subtlety and Stormkeeper holds |
| cb2 | `85811f3c79c` | a player's summon hits as its owner does; Black Powder from six enemies |
| cb3 | `6cd41e37a8c` | Black Powder from four enemies again |

**Result: no set shows more damage than lq11** (`damage.txt`). The second gather is 1.82, 1.81 and 1.73 M a second against 1.77 M in lq11 and 2.79 M
in the logs; the boss 0.89, 1.08 and 1.18 M against 1.10 M and 1.51 M.

- `stormfury.txt`: Stormkeepers without a Stormfury 20 of 108 (lq11), 14 of 58 (cb1), 1 of 53 (cb2), 2 of 53 (cb3), 0 of 18 in the logs.
- `logged-misses.txt`: no miss (hit type 0) among 17,016 hits of summons, which only four of the seven logs carry (the message of commit `85811f3c79c`
  says seven); players miss 0.3 percent.
- `by-spec-at-equal-creature-count.txt`: the holds of cb1 to cb3 pooled against lq8 to lq11 show neither a gain nor a proven loss.
- `subtlety-finishers.txt`: damage of a finisher or builder cast by living creatures. The message of commit `6cd41e37a8c` says the threshold of six took
  Subtlety in the second gather from 0.92 to 0.80 of the logged rogues; cb3 has the threshold of four and stands at the same height as cb2, so the waves
  do not show that. The damage of a cast is what supports four.
- `ancestors.txt`: Ancestors stand for the same share of the second gather as in the log and answer when they stand.
- `arrival.txt`: seconds from the gather's start to each dealer's first hit and fourth creature struck.
- `cooldowns.txt`: the second of every major cooldown, creatures alive in brackets.
