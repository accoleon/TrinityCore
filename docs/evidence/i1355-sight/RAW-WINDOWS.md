# Raw windows for docs/evidence/i1355-sight
Archive: stacks/evidence-archive-2026-12-02/docs/evidence/i1355-sight/

Three finder parties (Party-0-1/2/3: Protection Warrior, Discipline Priest or Holy Paladin, 3 Frost Mages) in
Den of Nalorakk (map 2825), each teleported by stage.sh to the tank spot (4435.3,-5501.8,99.33) and the blind spots.
- A: binary 21284c9c34 (unfixed), staged at t=1796258343776, window to t=1796258531678; reader output sight-A.txt.
- B: binary ff3e806276 (fixed), staged at t=1796258782203 in the same instances after the restart; sight-B.txt.

- c52cff80e3ee40bf7d6e0a55cee1583d  bots-events.sqlite (both windows; sight.py <file> <since_ms> [until_ms])
- 16ff508da582fc5d0b24a47e6b2b1f7c  Server-A.log
- 88bf958d6eb9f0f0529b72b09939aa11  Bots-A.log
- 85305186ab1da874c8172fd474113f55  Server-B.log
- d6308dcbb785e8c0cff85d78852e6f91  Bots-B.log

Second pass (walk.sh): parties Party-0-4 (Scheal as tank, Saheal, Samagea/b/c) and Party-0-5 (Satank, Sbheal,
Sbmagea/b/c), formed after the old runs ended (tanks logged out until the tankless end, then back in). Each episode
teleports the party to the shelter interior (4425.3,-5505.3,97.99), waits 6 s, then sends the tank on
`.bots moveto <tank> 4435.3 -5501.8 99.33 60 walk` and watches 30 s; 4 episodes per build.
- B2: binary d4573fed9b (source = ff3e806276), t=1796259970842..1796260173079; sight-B2.txt.
- A2: binary 21284c9c34, the same instances after the restart (the groups were renumbered Party-0-1/2),
  t=1796260221521..1796260423871; sight-A2.txt.

- 901ab949a6c92ab1110241316d8840c4  bots-events-A2B2.sqlite (both windows)
- 3c2a5e542e432182243127bbc10206e9  Server-B2.log
- 9ad8cebbc7bfd386d402a8fbbc61dbb6  Bots-B2.log
- 059dffb0da2bd46f10fe8fdfe2e4b667  walk-B2.txt (episode start stamps and console replies)
- f333ebe1909813c10e1ef611880a3543  Server-A2.log
- 9ff0bcd11f8dd1efbae65276e87a8825  Bots-A2.log
- efe65b3eea75fd2868a1873774daac6d  walk-A2.txt

Regression pass R3 (binary 4dceb6cdf2, the here pick also asks UnitsEyesMeet): one organic Den of Nalorakk run,
three finder parties in new instances - Party-0-3 (Sbtank, Saheal, Scmagea/b, Sbmagea; instance 4), Party-0-4
(Sctank, Sbheal, Samagea/b/c; instance 5), Party-0-5 (Satank, Scheal, Sbmageb/c, Scmagec; instance 3),
t=1796260876523..1796261903942; reader output r3-R3.txt (r3.py and sight.py).
- 8ca21b489579911f5c003e516ee21ece  bots-events-R3.sqlite
- 5d4992db46d159d5e8703e0fb59e8f86  Server-R3.log
- bc61ccffff7c86f8328e392283388186  Bots-R3.log
