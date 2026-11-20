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
