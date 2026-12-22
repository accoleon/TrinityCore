# The Hoardmonger at +24 and +20: why a healer or the Feral dies, and what three corrections change

Parties of `docs/evidence/i1903ea/den-key24.stage` and `den-key20.stage`, first pull only, fresh instance each. Base build
`8d2654a5d57`, corrected build `b066fd0a48c`, same `Bot.*` keys. The reference is Warcraft Logs `Rq8vjW6TXLaMwYPA#1` (+24, killed in
237.5 s, no death). Suffixes: `ba`..`bp` base, `ca`..`cp` corrected, `da`..`dp` a rejected fourth change; `l` and before are +24, `m`..`p` +20.

## Result

| | base, 12 at +24 | corrected, 12 at +24 | base, 4 at +20 | corrected, 4 at +20 |
|---|---|---|---|---|
| kills | 10 | 12 | 4 | 4 |
| kills with no death | 6 | 7 | 4 | 4 |
| deaths | 16 | 7 | 0 | 0 |
| kill time, median and range | 248 s, 241-264 | 247 s, 225-295 | 163 s, 158-165 | 163 s, 152-174 |
| lowest health of each killing pull before a death | 1 1 1 4 8 11 11 15 16 19 | 2 3 8 8 9 12 13 14 14 15 17 18 | 37 40 41 46 | 40 41 43 45 |

**10 of 12 against 12 of 12 does not separate the builds**: two more kills are within what one wave varies by. The lowest health of the
killing pulls moves from a median of 10 to 13 percent, and five killing pulls stay at 10 percent or less in both waves. The margin asked
for is not shown. What the waves do show is each mechanism below.

| mechanism, 12 pulls at +24 | base | corrected |
|---|---|---|
| healer's mana at 120 s, median | 96k | 149k |
| healer's mana at 180 s, median | 39k | 80k |
| Healing Wave a minute, median | 6.7 | 7.8 |
| Chain Heal a minute, median | 11.0 | 9.6 |
| median lowest health at volley 3 | 16 % | 27 % |
| pulls at 10 % or less at volley 3 | 4 | 1 |
| Bear Form at volley 3 / volley 5 | 2 / 3 | 9 / 8 |
| healer's potion before 60 s / 60-130 s / later | 3 / 7 / 2 | 1 / 8 / 3 |
| pulls at 10 % or less at bellow 6 | 2 | 4 |

The potion row did only part of its work: it no longer goes early, but 8 of 12 pulls drink at bellow 3 (89-94 s), so it is still missing at
bellow 6. Bellow 6 did not improve. Tables: `readers/wave-b.txt`, `wave-c.txt`, `bear-casts.txt`, `healer-bellows.txt`.

## Thin margin, not a regression

Party run 10 killed 6 of 6, run 11 5 of 9; the base wave killed 10 of 12. Between the two runs the soakers, the Toxic Spores touches a pull
and the members out of the healer's 40 yards (0-9 of 236-552 position samples a pull in both) are the same. Putrid Burst detonates only in
two wipes, after the healer's death.

## The deaths of runs 10 and 11 (`readers/deaths.txt`)

| group | deaths | cause |
|---|---|---|
| healer first | 3 of 4 wipes | 175.5 s bellow 5, 211.1 s bellow 6, 198.2 s two throws; no own defensive standing in any |
| Feral first | 1 of 4 wipes, and the one death of run 10 | 117.9 s and 196.7 s: two throws 2 s apart, no own defensive standing |
| after the healer's death | 15 | Hearty Bellow 5, Putrid Burst 4, throws 3, Toxic Spores 3 |

One more healer death (299.6 s, bellow 8) follows the Feral's in its wipe. The reader finds 1 and 20 deaths, one more in
run 11 than the 19 first counted; two of the 20 are second deaths of a resurrected member (wipes `wc` and `wd`).

## Against the reference (`readers/ref-seconds.txt`, `cyc.txt`, `hb.txt`)

- **84-96 s**: its Shaman stays at 65 % or more until a bellow at 96 s takes it to 25 %; Defensive Stance, Feint and Bear Form stand by
  then. Its mana there is 245-260k. Our base wave holds a
  median of 132k at 90 s, the corrected one 180k (`readers/mana-at.txt`).
- **194-219 s**: its Feral casts Barkskin and its Rogue Feint at 198 s, before the throws (lowest 52-60 %); at the bellow at 216 s the
  Shaman falls to 18 %, drinks its potion at 217 s and casts Healing Tide at 219 s, with 215-237k mana. At 195 s our base wave holds a
  median of 35k and the corrected one 64k, and the potion is spent before then in 11 and 9 of 12 pulls.
- Both sides fall to about 20 % at bellow 6: the reference has a potion, mana and Healing Tide left to come back with.

## Hypotheses that do not hold

- **Less maximum health in wipes**: the printed figure is the pull's minimum. Ancestral Vigor stands 85-98 % of the time in kills and wipes.
- **Pulls after a wipe start worse**: the three such pulls were kills; all four wipes were first pulls. Healer mana 273-284k at every pull.
- **Soak or walking code**: see above.

## Corrections

1. `7f4228a4c0b` the health potion is kept in a party's encounter until the health left goes within 1.2 s.
2. `6c409cd8a7e` the healer's mana budget reads a dungeon boss's own time left (it read 30 s), and Healing Wave goes on the lowest member
   ahead of Chain Heal.
3. `b066fd0a48c` the Feral takes Bear Form for the second of two throws when Frenzied Regeneration is spent.

Commit 2 has a unit test (`tests/game/BotManaBudget.cpp`). The rotation rows of 1, 2 and 3 have none: no offline evaluation of a row
exists, so they are covered by the parse and compile checks and by the wave only.

## Tried and rejected: Astral Shift kept for the latest bellows

`astral-shift-plan-rejected.diff.txt`, with its unit tests, all of which passed. Its wave (`readers/wave-d.txt`): 11 kills of 12, 12 deaths, lowest health
median 5 percent, and 6 of 12 pulls at 10 percent or less at bellow 6 against 4. It is not on the branch. The orders (`readers/astral-orders-wave-d.txt`) show two faults:

- freed at bellow 1, Astral Shift went to the throws at 30 s and was still recovering at bellow 3;
- the order for bellow 6, issued at 203.7 s, was withdrawn at 206.6 s for bellow 7, which most pulls do not reach.

The unit tests gave the planner only the bellows, with every turn known: neither the throws nor turns learned one at a time.

## Limits

- One wave per build, the base first. The learned table `bot_enemy_spell_damage` held 3 rows of this boss before the base wave and 6
  before the corrected one, so part of a difference can come from that and not from the code.
- The replay (`readers/hsim.py`) gave 282 deaths of 600 on the base, 177 with the three corrections. Its noise is about 10-16 deaths.
  It is a model fitted to 15 recorded pulls and is not proof.
- The three corrections were run together: the wave does not say what each gives alone.

## What remains

- The healer at bellow 6 (209-217 s): Astral Shift stood there in 1 of 12 corrected pulls. The raid cooldowns and the own defensives need
  one joint plan, tested with throws and with turns learned one at a time.
- The potion at bellow 3, for the same reason.
- Toxic Spores: 4.7M on the damage dealers against 0.14M in the reference, whose tank takes 28 of 42 touches. In the replay our tank dies when it takes them all.
