# i1135 raw windows

Archived under `stacks/evidence-archive-2026-11-20/docs/evidence/i1135/`:

| file | md5 |
|---|---|
| bots-events.sqlite | 1f281fa7a3b36918efad48c868b305d8 |
| Bots.log | e37d729a1737cd39ea386b7ee69bcbc2 |
| Server.log | f134926af4ee00a882a1dae379774162 |

Run is `run_id = 4` (build fadef78a4ec7+ = slice commits 78162f884f spell_monk.cpp + fadef78a4e world migration + the effect_value gate,
committed afterwards unchanged as 0a5a3efd34; the native/270 rotation from 2026_11_20_01_characters_bot_rotation_i1135.sql), six all-bot
Stockade parties (finder dungeon 12, map 34) entered at t = 1795196739910..917 (2026-11-20 17:45:39 UTC), right after the `reload config`
that set Bot.Dungeon.QueueWithoutPlayer = 1 (DungeonId 12, PartiesPerDungeon 6). Bots (guids 64-93, level 22, created with `.bots create`,
`.character level`, `.bots spec`, staged with `./stack.sh party`): damage Mwmag{a-l,n-r} 64-80 and Mwmags 93 (Arcane 62); tanks Mwtbma 81 and
Mwtbmb 82 (Brewmaster 268), Mwtwar 83 (Protection 73), Mwtpal 84 (Protection 66), Mwtdru 85 (Guardian 104), Mwtdek 86 (Blood 250);
healers Mwhea..Mwhef 87-92 (Mistweaver 270). Gear: the finder role-set pass, no GM gear command.
`python3 -I analyze.py <sqlite> 4 600 <Server.log>` produces `analysis.txt` (hall window = 600 s from each party's first map 34 entry).
Server.log is the whole boot (the run's only boot; its `MonkMistweaver:` lines carry no timestamp and are counted over the boot).
Bots.log starts at the `reload config` (17:45:39 UTC) and ends after the window (saveall at about 17:58 UTC).

## Run 6 (the Mana Tea follow-up; analysis.txt and acceptance.out; run 4's are analysis-run4.txt and acceptance-run4.out)

Archived under `stacks/evidence-archive-2026-11-20/docs/evidence/i1135/run6/`:

| file | md5 |
|---|---|
| bots-events.sqlite | 0bbd9bf11fccafcb5dc7c86d0706133b |
| Bots.log | a343a21ad14e802a9b4de902b14fab8e |
| Server.log | f88ae738c96626e5d13f6b0df8d314f4 |
| tea-stacks.txt | e8ee6bdbbdc2fd3bf3152799566d78d1 |

Run is `run_id = 6` (build 3792d4c14bb6+ = slice commit 3792d4c14b + the in-combat cancel_channel change committed unchanged as 5325d2c3e6;
the rotation migration re-applied with the Mana Tea one-stack start and overflow / 50% cut rows). The same 30 bots; the queue state survived
the restart, so at boot (18:38:36 UTC) the parties re-entered fresh map 34 instances (`finder queue` rows `seat_adopted`, "login after a
shutdown that kept the seat"): four parties at t = 1795199927606..647, the two Brewmaster parties re-formed (groups 7 and 8) and entered at
1795199987721. `python3 -I analyze.py <sqlite> 6 600 <Server.log> <tea-stacks.txt>` produces `analysis.txt`. `tea-stacks.txt` samples each
healer's 115867 stacks with `.bots aura <healer> 115867` (one line per healer about every 7 s) from 1795200046 to 1795200530: it misses
each party's first 60-120 s and the Brewmaster parties' last 58 s. Server.log and Bots.log are this boot only.

## Run 9 (posture_from; analysis.txt and acceptance.out; run 6's are analysis-run6.txt and acceptance-run6.out)

Archived under `stacks/evidence-archive-2026-11-20/docs/evidence/i1135/run9/`:

| file | md5 |
|---|---|
| bots-events.sqlite | b6555a31a6fb82c6384911d4e81e91cb |
| Bots.log | ee5dc70c77c72c79cdb2cd4e649b0166 |
| Server.log | a81b8830f5d552017f7bc9665a861cbf |

Run is `run_id = 9` (build 1f60fd9df4de+ = the posture_from engine and schema change committed unchanged as cf231db30b). It holds two
queues. The first (t = 1795201887203..328) started at a restart with the bots logging in inside the hall after a `.bots teleport` to the
entrance did not hold (the bots walked back before the save): first pulls of 15-23 attackers, analysis-run9-hall-login.txt
(`analyze.py <sqlite> 9 600 - - Mwhe Mwt`, its Server.log rows not separated). The second is the run: the 30 bots teleported out of the
dungeon (`.bots teleport <bot> TheStockade`, map 0) with Bot.Dungeon.QueueWithoutPlayer = 0, saved, then QueueWithoutPlayer = 1 +
`reload config` at 19:22:58 UTC; the six parties entered fresh map 34 instances at the entrance at t = 1795202579169..171.
`python3 -I analyze.py <sqlite> 9 600 <Server.log> - Mwhe Mwt 1795202579000` produces `analysis.txt`. Server.log and Bots.log start at that
`reload config` (a reload rolls both) and end after the window.
