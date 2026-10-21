# Item 775 - a bot that cannot complete a guide step stops with a traceable reason

Slice `slice-775`, final binary `b76a0199cfd0` (branch `slice/slice-775`). Raw windows are archived outside
the tree (`RAW-WINDOWS.md`). Acceptance file: `acceptance.check` (run with
`tools/observe/observe slice-775 check --since-boot docs/evidence/i775-stop/acceptance.check`).
Site-by-site verdicts: `advance-sites.md`.

## What runs

- **FailStep** (`BotQuestMgr::FailStep`): every give-up of the step controller except the correct skips
  (TakeQuestFailure::Variant, Structural/quest_declined) calls it. First failure of a step: the ledger row the
  caller wrote stays, `character_bot_route.step_attempts = 1` + `fail_step = <step>`, line
  `Bot '<n>' failed <guide> step <s> (<action>, quest <q>): <reason> - <detail>; relogging to retry the step once`,
  the bot is halted and its logout is queued; `BotMgr::Update` (world thread) logs it out after the pool's
  reconcile, and a later reconcile logs it back in (`retrying <guide> step <s> after a relog (1 failed attempt(s)
  so far; resumed at step <r>)`). Second failure of the same step: `bot_stopped` row (attempts 2, build =
  `GitRevision::GetHash()`), line `Bot '<n>' stopped at <guide> step <s> (quest <q>): <reason> - <detail>`,
  logout; `StartPool`, `Reconcile` and `IdleMembers` skip a stopped guid. A manual `.bots login` brings it up
  idle (UpdateBot returns before any route work), stop kept. `.bots resume <name|all>` (RBAC 1024) deletes the
  row; boot deletes rows of another build.
- **ding / grind**: `action='ding'` (`BotGuideAction::Ding`, `ding_level`) advances at level >= N, else
  `Grind` (XP-giving, level <= bot, non-elite mobs within `Bot.Questing.GrindRadius` of the step point);
  `RefuseTargetAboveBot` grinds instead of giving up. `level_grind` ledger row per grind,
  `level_grind_failed` (no mob for 60 s, or `Bot.Questing.GrindBudget` minutes) stops via FailStep.

## Route import (777/780 compiler, `tooling/i780` @ b0dc2ea, scratch copy, `--db` the slice world DB)

`ding steps (level gates): 190`; `id-less talk rows: block=2377, name_quest=145, name_unknown=133,
name_ambiguous=121, name_spawn=36, name=6, block_name=6 -> 254 still without an npc_id (summary.json
talk_unbound)`; `#include: 1210 line(s) expanded -> 10803 row(s); undefined ... 57 use(s) of 6 name(s)`.
Import into the slice: `done. bot_guide_step rows: 223240, bot_guide_map rows: 960, bot_instance_route rows: 4198`.
Slice DB: 190 `ding` rows, all with `ding_level`; 254 talk/target rows with `npc_id IS NULL`; 0 `tip` rows on
world (non-instance) steps.

## Findings during the run (each fixed and committed before the final window)

1. `use_no_target` stopped six Human bots at Human Starter step 172 (`use 58362`, quest 26391): the use line has
   no point of its own and the bot searched from 258 yd away. Fix 25aaa73514 walks to the inherited point;
   fix 1e62eff1ad hands a use line over to its group's objective step of the same quest (the step that hunts
   the fire-trigger spawns). Robert then `turned in quest 26391`.
2. A stop cleared by resume / other-build delete left `step_attempts = 2` and the next failure stopped with no
   relog (92bfc14cc5: only 1 is restored).
3. A turn-in's failure (detected after its rewinds) relogged forever: the resumed cursor lands on the group's
   earlier steps and the count was keyed to the cursor step (b76a0199cf: `fail_step`, migration
   2026_10_21_02).
4. Erased bots' enabled roster rows were logged in by `StartPool` onto game accounts the new bots reuse - the
   slice crash-looped every ~25 s (817cfff6fb: LoadRoster drops rows with no character-cache entry; StartPool
   also skips stopped bots).

## The 60-minute window (boot 20:05:54Z -> 21:06:18Z, binary b76a0199cfd0, 0 restarts)

`tools/observe/observe slice-775 logs --log Bots.log --since-boot --match count --grep ...` at 21:06Z:

```
0	giving up on quest
0	skipping quest
0	moving past its steps
0	declining quest
13	turned in quest
13	accepted quest
24	relogging to retry
24	retrying .* after a relog
21	stopped at .* step
10	resumed by a GM
0	level grind
0	grinding
```

`.bots resume all` was run once at 20:29:28Z (`9 stopped bot(s) resumed.`) so the stopped bots quested the
rest of the window; every one went through a fresh fail -> relog -> retry -> stop cycle. `bot_stopped` at 21:06Z
(all 11 bots stopped, offline, attempts 2, build b76a0199cfd0):

| bot | guide | step | quest | reason |
|---|---|---|---|---|
| Robert (Human warrior) | Classic (1-70)\Kalimdor\Bloodmyst Isle (1-70) | 1 | 9625 | prereq_missing (9623, a Draenei quest) |
| Hadrian (Human DK) | Starter Guides\Death Knight Starter | 6 | 12619 | no_drop_source (item 38631) |
| Gilthanas (Night Elf druid) | Classic (1-70)\Kalimdor\Bloodmyst Isle (1-70) | 1 | 9625 | prereq_missing |
| Marius, Carlin, Anders, Halian, Adorian, Koby | Starter Guides\Human Starter | 177 | 26391 | objective_no_credit (0-3 of 8 fires after 3 rewinds) |
| Flanagan (Dwarf shaman) | Starter Guides\Dwarf Starter | 9 | 24471 | objective_no_credit (credit 37079 has no spawn / KillCredit) |
| Caleb (Human paladin) | Classic (1-70)\Eastern Kingdoms\Elwynn Forest (1-70) | 80 | 112 | step_kills_bot |

## Acceptance

1. `SHOW CREATE TABLE bot_stopped`: guid BIGINT PK, kind enum('quest','route'), guide_key, step, quest_id, reason,
   detail TEXT, attempts, build, stopped_at. `updates`: 2026_10_21_01_characters_bot_stopped.sql,
   2026_10_21_02_characters_bot_route_fail_step.sql, 2026_10_21_01_auth_bots_resume_command.sql RELEASED.
   DBErrors.log: 0 lines naming bot_stopped / ding_level / fail_step / step_attempts.
2. The counts above: 0 / 0 / 0.
3. Hadrian on b76a0199cfd0: `failed ... step 6 (collect, quest 12619): no_drop_source ... relogging to retry the
   step once` -> `retrying ... step 6 after a relog (1 failed attempt(s) so far; resumed at step 6)` -> `stopped
   at ... step 6 (quest 12619): no_drop_source - ...` (row attempts 2, stopped_at 20:06:12) -> offline 724 s,
   2/3 logins (wait timeout) -> `.bots resume Hadrian` -> row gone -> `Logging in bot 'Hadrian'` -> `resumed guide
   route 'Leveling Guides\Starter Guides\Death Knight Starter' at step 6/286`. A manual `.bots login` of a stopped
   bot (build 1e62eff1ad): online 1, row kept, no route line in 60 s.
4. `UPDATE bot_stopped SET build='0000deadbeef' WHERE guid=180`, restart: `Bot stops: deleted 1 bot_stopped row(s)
   written by another build (this build b76a0199cfd0)`, the other 10 `stay stopped`, `Bot pool brought 1 of 11
   bot(s) online at startup` (only Robert).
5. No bot reached a `ding` row; not staged.
6. `rg -n "RestoreGivenUpQuests|MaybeLeaveFatalRoute|RouteLeaveGiveUps" src` = 0.
7. `advance-sites.md`.
8. In the hand-back (`## Run timeline`).

`acceptance.check` on the acceptance-4 boot: 15 passed, 0 failed (`check-final.log` in the archive).

## Observations (not fixed here)

- Human Starter quest 26391 (8 fires, 12 `42940` trigger spawns, 7 bots): bots credit 0-3 fires and stop at the
  turn-in (`objective_no_credit ... unchanged after 3 rewind(s)`). The pre-775 ledger has the same shape
  (`objective total 2/5 at the give-up after 3 rewind(s)`).
- After the Human Starter, the chained successor Elwynn Forest was not always taken: Robert `finished guide
  'Human Starter' with no successor; re-selected Darkshore (5-70)`, then `Bloodmyst Isle (1-70)` (map 530),
  whose step 1 (accept 9625) needs the Draenei quest 9623 - `prereq_missing` stop. Gilthanas (Night Elf, L1)
  was selected straight onto Bloodmyst Isle. Before this item that guide was walked as a chain of
  `prereq_missing` skips.
- The interaction clock keeps running while a bot fights or retreats before its step action (Robert's priest-only
  accept 28786 at Human Starter step 58, Halian's 30 s talk step 176): today's budget, now ending in a relog.
- No bot reached a `ding` row (the lowest gates are `ding 10` in War Campaign / Monk Quests / Shadowlands story
  guides; every bot was on a starter guide). Not staged, per the brief.
