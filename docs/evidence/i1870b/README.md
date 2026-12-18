# Item 1870: BotConfig snapshot, re-applied on the current layout (slice i1870b)

Base `bots` 8d48ae7a80. Branch `slice/i1870b`: aae99c8501 (the change), 3f2a3b3ea7 (Catch2 runner), then this evidence.

## Change

`BotConfig.{h,cpp}` and `tests/game/BotConfig.cpp` carried over from slice/i1870a; every `Bot.*` read site on the current
files (BotDungeonMgr.cpp monolithic, the ten BotRotationMgr*.cpp parts, the quest controller) converted with a
script that maps a site's key to the loader's member (`sConfigMgr->Get*Default("Bot.X", d)`, `Cfg("Bot.X", d)` and
`ConfigSecondsToMs("Bot.X", d)`), after checking every site default against the loader default (all equal, symbolic
constants resolved). Manual: `Bot.AI.SlowLayerIntervalMs` is `AI.SlowLayerIntervalMs` (BotAI::SlowLayerIntervalMs
keeps the 0..1000 clamp; BotAI::ReloadTickConfig and BotMgr's 10 s re-read are gone), `QuestDebugOn` reads the
snapshot, the assist mark lists and the dungeon/raid id lists use the parsed vectors, `ConfiguredDungeonIds`,
`Cfg` and the string form of `ConfigSecondsToMs` are gone. Default constants left with no reader are removed; the
comments of the pull gate and `GuideWalkTimeoutSeconds` move to their BotConfig members.

`git grep -c 'sConfigMgr->Get' -- src/server/game/Bots`: 398 before (plus 41 `Cfg`, 8 `ConfigSecondsToMs`, 6
`ConfiguredDungeonIds` wrapper calls), 272 after = 263 loader lines in BotConfig.cpp + 9 left on purpose
(`Death.DungeonReviveAtEntrance`, not a Bot key, on bot death; `Bot.StartFastForward.*` and `Bot.StartParkExit.Maps`,
function-static, read once).

## Checks

- Build: `./dev-loop.sh --stack i1870b` green (-Werror).
- `tests/run-offline-tests.sh` in the slice builder: `All tests passed (18 assertions in 1 test case)`.
- `bot-state-teardown.py --ref slice/i1870b`: ok (0 failing). `bot-conf-keys.py --ref slice/i1870b`: `ok 284 conf keys match
  268 code literals`. Comment markers on `git diff bots slice/i1870b -- src tests` (`addedCommentHits`): 0.
- `.reload config` (`reload-windows.tsv`, arm B build): `Bot.AI.SlowLayerIntervalMs` 100 -> 0 at 14:14:51 PST: ai_spec_talent
  calls/min 86 969 -> 858 255 (= ai_update calls, every tick); back to 100 at 14:17:22: 86 989.

## Per-tick cost (one slice, rebuilt between arms; `botperf-{base,after}.tsv`, `botperf-compare.tsv`)

Load per arm, staged in one worldserver: `i1892a/perf-load.stage` (`--suffix x` arm A, `y` arm B: 80 questers, the Den
party, two idle parties) + ten `i1877a/den.stage` copies (`--suffix a..j` / `k..t`); 145 bots online. Window = staging
end + 5 .. + 20 min, the parties pulling. Host load 5-8 on 32 cores during both windows.

| timer | calls/min base / after | mean us base | after | delta | core % base | after |
|---|---|---|---|---|---|---|
| ai_update | 860 256 / 855 365 | 21.93 | 18.57 | -15.3 % | 31.45 | 26.47 |
| ai_instance_party | 326 304 / 324 449 | 16.35 | 13.30 | -18.7 % | 8.89 | 7.19 |
| dungeon_update_bot | 399 796 / 393 472 | 12.84 | 10.63 | -17.2 % | 8.56 | 6.97 |
| rotation_update_bot | 859 489 / 854 744 | 4.10 | 3.63 | -11.5 % | 5.88 | 5.17 |
| ai_prelude | 860 256 / 855 365 | 2.34 | 2.14 | -8.5 % | 3.36 | 3.05 |
| quest_update_bot | 71 413 / 67 289 | 13.43 | 11.88 | -11.5 % | 1.60 | 1.33 |
| ai_hazard_spacing | 859 644 / 854 764 | 0.34 | 0.22 | -35.3 % | 0.49 | 0.31 |
| ai_spec_talent | 86 840 / 86 630 | 2.88 | 2.83 | -1.7 % | 0.42 | 0.41 |
| ai_upkeep | 1 719 287 / 1 709 529 | 0.14 | 0.10 | -28.6 % | 0.41 | 0.28 |
| ai_combat_facing | 860 256 / 855 365 | 0.19 | 0.12 | -36.8 % | 0.28 | 0.18 |
| dungeon_wipe | 325 204 / 323 428 | 0.78 | 0.03 | -96.2 % | 0.43 | 0.02 |
| rotation_resurrect | 859 489 / 854 744 | 0.14 | 0.03 | -78.6 % | 0.19 | 0.04 |
| rotation_heal_swap | 859 489 / 854 744 | 0.12 | 0.02 | -83.3 % | 0.17 | 0.03 |

The timers whose body is mostly a config read fall most (dungeon_wipe, rotation_heal_swap, rotation_resurrect). One A/B
pair on one slice; slice i1870a measured 110 ns -> 0.75 ns per read offline.

## Regression

Questing (`regress-{base,after}.tsv`, same windows): Guide.quest.turned_in 536/h (26 bots) -> 584/h (29 bots), +9.0 %;
Guide.step.stuck 0 / 0; Pool.park.parked 4/h / 4/h. The stage runner reused 1 existing questing bot in arm A and 8 in
arm B (generated names matching bots of earlier rounds in the slice's characters database), so a few questers did
not start fresh.

Den of Nalorakk (`den-runs.tsv`): 11 runs per arm (copies a..j + x base, k..t + y after), all finished, 3/3 bosses,
0 deaths, 0 wipes; run seconds median base 1312 (1259-1359), after 1316 (1284-1370). (The `-` row is the discarded first round.)

Rotation leg (`rotation-runs.tsv`, `rotation-welch.tsv`; `cfg` = after; per run the three kills pooled by duration):

| spec | n | base dps | after dps | dps delta | cpm base / after | cpm delta | Welch t |
|---|---|---|---|---|---|---|---|
| DeathKnight-Frost | 11/11 | 53 382 | 53 475 | +0.2 % | 57.2 / 56.4 | -1.4 % | +0.04 |
| Druid-Guardian | 11/11 | 66 975 | 66 875 | -0.1 % | 79.7 / 79.0 | -0.9 % | -0.03 |
| Druid-Restoration | 11/11 | 14 167 | 14 483 | +2.2 % | 42.6 / 42.5 | -0.2 % | +0.62 |
| Hunter-BeastMastery | 11/11 | 118 268 | 116 145 | -1.8 % | 47.8 / 48.0 | +0.3 % | -0.55 |
| Mage-Arcane | 11/11 | 101 070 | 98 749 | -2.3 % | 42.9 / 43.7 | +1.8 % | -0.33 |

## Scripts

`group_encounters.py` (encounter JSON per Den copy), `compare_arms.py`; reused from bots: `i1892a/botperf_summary.py`,
`i1892a/regress.py`, `i1892a/botperf_windows.py`, `i1881a/den_runs.py`, `i1881a/rotation_runs.py`, `i1881a/rotation_welch.py`.
