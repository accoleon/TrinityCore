# i1140 raw windows

Archived under `stacks/evidence-archive-2026-11-23/docs/evidence/i1140/`:

| file | md5 |
|---|---|
| boots/Server.log.boot-f3fdee97-before | 405a5bcd14c729a0f041558d0d5faafa |
| boots/Server.log.boot-first-build | 36717619534d8dadd573fbc05dac985e |
| run3/aura-samples.txt | dc98fc82186f790e9ae8dc49b537118e |
| run3/aura-samples.txt.waits | 63bf72e3778a9bfa91954ce325023b50 |
| run3/bots-events.sqlite | 2ea57479bd87aa3612b2ce455bfc641b |
| run3/Bots.log | c8776fef7681e9305e21edee5929d97d |
| run3/Server.log | f939ce7b305015000b9ae5e5904dff35 |
| run4/aura-samples.txt | f336fd31d2f17fd54b4c5ed2083e144d |
| run4/aura-samples.txt.waits | f88738d58340536ff1cc3ff0e21dfff0 |
| run4/bots-events.sqlite | 67eb3fd0a52a9683399ed7bffa040f51 |
| run4/Bots.log | 69834cda8d562471a1682ff5360469d6 |
| run4/elixir-staging.txt | b114c6a579696d85366405b92e22ddb3 |
| run4/elixir-staging.txt.waits | 963e2f7cb8ff704639dc684eab18b903 |
| run4/Server.log | bd4fa7f074b991d1bf788c79d5782cca |
| run4/Server.log.boot-to-queue | 08424420db48ab4378848b9c087c3452 |
| run5/aura-samples.txt | 7c472428f15b0a63d8a305bba03396aa |
| run5/aura-samples.txt.waits | 9614431ea6085b6feffa7cbcace78bb5 |
| run5/bots-events.sqlite | 14a50318b56afb99ee4b1fe238bf6417 |
| run5/Bots.log | be335b438d28c2cb18c52dc75763efdd |
| run5/Server.log | ee0c135a4e89ba147e015f348de5f9b0 |
| run5/Server.log.boot-to-queue | d16e2be318ea4a8ccb5ad86dafd02d2d |

Staging (all runs): 25 bots made with `.bots create` (damage Arcane Mage 62 Mwmag{a-l,n,o} guids 84-97 and Mwmags 108; tanks
Mwtbma 98 Brewmaster 268, Mwtwar 99 Protection 73, Mwtpal 100 Protection 66, Mwtdru 101 Guardian 104, Mwtdek 102 Blood 250;
healers Mwhea..Mwhee 103-107 Mistweaver 270), `.character level <bot> 30`, `.bots spec`, `.bots goal <bot> none`,
`./stack.sh party slice-i1140 <25 names>`; slice bots.conf Bot.AutoLogin.Min = 0, Max = 25, Bot.Dungeon.DungeonId = 12,
PartiesPerDungeon = 5. Each window: the bots out of the dungeon (`.bots teleport <bot> TheStockade`) with
QueueWithoutPlayer = 0, `saveall`, then QueueWithoutPlayer = 1 + `reload config` (a reload rolls Server.log and Bots.log);
five parties (tank guid < healer guid < damage guids) entered fresh map 34 instances at the entrance.

- `boots/`: the first boot of the slice on the seeded binary f3fdee97913d (the three Save Them All 389579 Validate ERROR
  lines) and the first boot of this branch's build (none).
- run 3 (`run_id = 3`, build of 8b96a54c03): level 30, entry t = 1795456958446..447, window 600 s. `analysis-run3-level30.txt`
  = `python3 -I analyze.py run3/bots-events.sqlite 3 run3/Server.log 600 1795456958000 run3/aura-samples.txt`. Crane Style
  read a 0 yd radius here (fixed in 34da0f6acc) and Gust of Mists 191894 healed for about 2 (fixed in 04a0b862e7).
- run 4 (`run_id = 4`, build of 34da0f6acc): entry t = 1795457683817..820 at level 30, the healers then levelled to 31 inside
  map 34 (`.character level <healer> 31`). `elixir-staging.txt`: `.bots set <healer> hp 35` every 60 s (the task's
  `.modify hp` line for Healing Elixir); each healer it left out of combat ate food and sat, and a seated bot's casts do not
  proc (Aura::GetProcEffectMask, IsStandState). `analysis-run4-level31.txt` = `analyze.py run4/bots-events.sqlite 4
  run4/Server.log 600 1795457683000 run4/aura-samples.txt`. Way of the Crane's Spinning Crane Kick heal read its target
  count from a non-aura effect and healed nobody (fixed in 04a0b862e7).
- run 5 (`run_id = 5`, build of 8fae005a00): the level-31 healers were out of the finder's range (10-30): set back to 30,
  queued, entry t = 1795458768358..773353, levelled to 31 inside map 34 at t + 79 s. The level 31 -> 30 -> 31 round left
  388779 known without its aura until `.bots spec <healer> 270` (t + 410 s) and `.reset talents <healer>` (t + 487..532 s),
  after which the bot's own talent pass re-learned the build; both reset the healers' mana to 50 (a spec change), so run 5's
  mana regression reads the first 405 s. `analysis-run5-final.txt` = `analyze.py run5/bots-events.sqlite 5 <Server.log lines
  1..12048> 600 1795458700000 run5/aura-samples.txt`; `analysis-run5-way-of-the-crane.txt` = `analyze.py
  run5/bots-events.sqlite 5 <Server.log lines 12049..end> 280 1795458700000 - 1795459340000` (the Way of the Crane part,
  after the talent reset). `acceptance.out` = `tools/observe/observe slice-i1140 check docs/evidence/i1140/acceptance.check`
  over run 5's Server.log.
- `aura-samples.txt`: `.bots aura <healer> 202090` and `.bots aura <healer> 450334` for each healer about every 7 s.
