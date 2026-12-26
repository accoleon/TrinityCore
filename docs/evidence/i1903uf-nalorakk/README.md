# Nalorakk's opening: the burst began 8 to 10 s after its window

Base 0d85c463b4f, change fdff7e25a6e. **No wave was played on this commit**: the acceptance is not run. All readings of our side are of i1903tu's archive (commit 12b270e7581, nine fights on `blood` at +21: ua to ue reached, uk to un staged).

## The logs (`tables/first20-logs.txt`, `tables/opening-logs.txt`, 18 logs, 13 with a carried pack)

- The Rogue presses Goremaw's Bite and then Shadow Blades, Shadow Dance and Secret Technique within 1 to 2 s of it. In log 26968381, the plan of route `blood`, 8 s lie between them: Bite at second 2, Blades at 10, when its pack arrives (3 of 5 at the boss at second 10, 0 at second 6).
- With a pack the burst falls either at second 3 to 5 (22980036 with the pack there at second 4 to 5; 26976463, 27177711, 27217303 on the boss alone, ahead of the pack) or at second 8 to 17, as the pack comes (22537757, 23351536, 26968381, 27263458, 27596246, 27681167, 27700909).
- Without a pack: second 3 to 6 in 27648502, 24460440; 23320902 and 24953478 press Shadow Dance then and Shadow Blades at second 25.

## Ours (`tables/first20-i1903tu.txt`, `tables/order-moments-i1903tu.txt`)

The window opened at 2.3 to 10.5 s; its presses were ordered at the plan's offsets from there: Shadow Blades +7.7 s, Ascendance +7.8, Colossus Smash +8.9, Bladestorm +15.8. So Shadow Blades was due at second 10.0 to 18.2 in nine of nine fights.
Those offsets hold log 26968381's own wait for its pack, and our window has already waited for ours. `BotBurstPlan::PackMoments` takes that wait out, but was applied to the windows of a stand only.

M on the boss in the first 20 s, medians:

| member | log 22980036 | log 26968381 | staged | reached |
|---|---|---|---|---|
| Elemental | 7.2 | 3.1 | 3.2 | 3.7 |
| Subtlety | 6.2 | 6.7 | 5.2 | 3.3 |
| Arms | 5.1 | 3.1 | 2.2 | 3.5 |
| Blood | 2.8 | 1.8 | 2.6 | 2.1 |
| Holy | 2.2 | 0.5 | 1.1 | 0.7 |

**Log 22980036 opens Nalorakk with Heroism (second 1). Route `blood` has none there**: its plan spends it on route pull 32, about 200 to 245 s before him in ua to ue, and the staged uk to un had none in the readings.
The 23.5 M asked for is thus a Heroism opening; log 26968381, whose plan `blood` plays, does 15.2 M in the same seconds without one. How much of the gap is Heroism is not measured.

Some presses were refused or late besides (`order-moments`): 15 presses in six of the nine fights, among them Stormkeeper in ua, ud, uk, ul and um, Colossus Smash and Bladestorm in ul and um. Not traced; they are taken to have been spent on the pack before him, which is not checked.

## The pack dead before the boss: ul and um as uk

`leftover refused ... boss_door`: uk at -59 to -29 s, ul at -62 to -53, um at -60, with the floor ready since -66 to -61. The pack, drawn at -88 to -87, died at -23 to -5 (ul) and -22 to -5 (um); the walk to the boss came after it at -9 and -7.
`BotCarryRules::InsideByPull` of the base is made for that refusal. Not played.

## The change

`Window::OpensOnPack`: a stand's window or a boss's first. `PackMoments` applies to both, for the damage dealers: the member's first press goes at the opening, each next one at most `StepGapMs` (3 s) after. On `blood`: Shadow Blades at +3.0 s for +7.7, Colossus Smash at 0 for +8.9.
It holds for every boss with a first window, the Sentinel of Winter included. No guide change, so no patch and no new SQL.

## Checks (`tables/tests.txt`)

Unit tests, tidy gate and SQL check pass. The committed source booted with its revision (6a552f65959, the evidence commit on fdff7e25a6e).

## Open

- The wave, and with it: the pack at the first window, the two rules of the base, the first 20 s, the fight, deaths, the world update diff.
- Cooldowns a staged party starts with: the stage lines of i1903tu are not compared with i1903tl's whole keys.
- The share of cleave in the damage on the boss, and distance as a cause: not read.

`readers/first20.py` and `opening.py` need `SH_TMP` and the pickles in `/tmp/i1903si`; `order_moments.py DB 246404 26` needs only the archive.
