# Item 368 - `ObjectMgr::ParseSpawnDifficulties` whitespace tolerance - A/B boot evidence

Slice `spawndiff-ws`, branch `slice/spawndiff-ws`, based on `bots` @ `818c76427d4e`.
Binary banner: `TrinityCore rev. 818c76427d4e+ 2026-10-07 22:31:59 -0700 (slice/spawndiff-ws branch) (Linux, x86_64, Release, Static)`
(the `+` is the fix in the working tree at build time).

Map 1594's DB2 `MapDifficulty` set, read with `dev-tools/wowdb2 find MapDifficulty MapID=1594`:

```
3832 ID=3832 DifficultyID=1  MaxPlayers=5 ContentTuningID=1228
3987 ID=3987 DifficultyID=2  MaxPlayers=5 ItemContext=2 ContentTuningID=1250
3988 ID=3988 DifficultyID=23 LockID=150 ResetInterval=2 MaxPlayers=5 ItemContext=23 Flags=2 ContentTuningID=1260
4134 ID=4134 DifficultyID=8  MaxPlayers=5 ItemContext=16 Flags=64 ContentTuningID=1279
```

i.e. exactly `{1,2,8,23}` - **difficulty 4 is not supported for map 1594**.

## Data (544 creature rows on map 1594)

```
UPDATE creature SET spawnDifficulties='1, 2, 8, 23, 4' WHERE map=1594 AND spawnDifficulties='1,2,8,23';
  ROW_COUNT() = 544      -> GROUP BY: '1, 2, 8, 23, 4' = 544 rows
```

```
UPDATE creature SET spawnDifficulties='1, 2, 8, 23' WHERE map=1594 AND spawnDifficulties='1, 2, 8, 23, 4';
  ROW_COUNT() = 544      -> GROUP BY: '1, 2, 8, 23' = 544 rows
```

The rows end the run at `'1, 2, 8, 23'`: the parse changed, not the data.

## Counts

The per-row `unsupported difficulty` errors go to `logs/worldserver/DBErrors.log` (NOT `Server.log`); that
file is rewritten on every boot, so a boot's count is read directly:

```
f=stacks/active/spawndiff-ws/logs/worldserver/DBErrors.log
grep -c 'unsupported difficulty'                        "$f"
grep -c 'unsupported difficulty 0 for map'              "$f"
grep -c 'unsupported difficulty 4 for map'              "$f"
```

| boot | binary | rows on map 1594 | total | `difficulty 0` | `difficulty 4` |
|------|--------|------------------|-------|----------------|----------------|
| 1 (initial, before the spaced literal) | unfixed | `1,2,8,23` | 0 | 0 | 0 |
| 2 (Arm A) | unfixed | `1, 2, 8, 23, 4` | **2176** | **2176** | 0 |
| 3 (Arm B) | fixed | `1, 2, 8, 23, 4` | **544** | **0** | **544** |
| 4 (third boot) | fixed | `1, 2, 8, 23` | **0** | 0 | 0 |

Every boot logged `World initialized in 0 minutes 9 seconds` (fresh `Server.log` per boot).

Arm A sample (`DBErrors.log`):

```
Table `creature` has creature (GUID: 70033281) has unsupported difficulty 0 for map (Id: 1594).
Table `creature` has creature (GUID: 70033282) has unsupported difficulty 0 for map (Id: 1594).
Table `creature` has creature (GUID: 70033283) has unsupported difficulty 0 for map (Id: 1594).
```

Note: with the bug, all four padded tokens (`2`, `8`, `23`, `4`) fail `std::from_chars` and become
`DIFFICULTY_NONE` (0), so every one of the 4 lines per row names `difficulty 0` - none names `4`. (The
ticket expected 3x0 + 1x4; the trailing ` 4` is padded too, hence 4x0.)

Arm B sample (`DBErrors.log`):

```
Table `creature` has creature (GUID: 70033281) has unsupported difficulty 4 for map (Id: 1594).
Table `creature` has creature (GUID: 70033282) has unsupported difficulty 4 for map (Id: 1594).
Table `creature` has creature (GUID: 70033283) has unsupported difficulty 4 for map (Id: 1594).
```

## Invariants

1. Arm B has **zero** lines naming `difficulty 0` (Arm A had 2176) - the padded `2`, ` 8`, ` 23` now parse.
2. The third boot (rows restored to `'1, 2, 8, 23'`) has **zero** `unsupported difficulty` lines at all -
   the original item-358 symptom is gone.

## Fix

`src/server/game/Globals/ObjectMgr.cpp`, `ObjectMgr::ParseSpawnDifficulties`: the token is trimmed before
conversion. `Trinity::StringTo` / `Trinity::Tokenize` and every other call site are untouched; a genuinely
unparsable token still falls back to `DIFFICULTY_NONE` exactly as before.
