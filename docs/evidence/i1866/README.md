# take run: a take from one take file (item 1866)

`tools/take/take run <file> [--slice NAME]` (root branch `work/i1866-take`) records a take from a stage file plus a
`take` block; `take validate --help` documents the format. Each of the 12 phases checks its post-condition and is
recorded in `stacks/active/<slice>/take/state.json`; `take resume|retake|status <slice>` work on it.

## Takes

| take file | slice | `take run` output | state | result |
|---|---|---|---|---|
| `stockade-full-run.take` (camera Taketank alone, `content queue 12 tank`, `stop run-end +5`) | i1866 (existing, 4k60, built with the stage change below) | `stockade-take-run.txt` | `stockade-state.json` | run end `ended_by=finished done=3 total=3`, 25 pulls, 0 deaths; 827.6 s at 60.00 fps; check pass |
| `twin-fangs-healer.take` (`stage docs/reference/wcl/3421-raid-finder-twin-fangs.stage`, camera Traefoumian view raid, `content staged`, `start before-pull`, `stop kill 3421 +5`) | i1866r (made by the run: `stack.sh new`) | `twin-fangs-take-run.txt` | `twin-fangs-state.json` | The Twin Fangs kill 349.1 s into the take; 354.2 s at 59.99 fps; check pass |

`twin-fangs-healer.staged.stage` is the stage text the run staged: the reference file with `camera Traefoumian`
added to its raid block by the take.

Earlier attempts, kept for the defects they found: `stockade-attempt1.txt` (`ui-seed` takes `--view` before the
name; `screen --wait-for` refuses `--no-shot`; recorded after two `take resume`, check pass) and
`stockade-attempt2.txt` (`launch --no-harness` failed: every `addon install --secure` put WowTestHarness back and the
next park nested it inside the earlier parked copy).

## Stage change (slice tree)

- `BotStageFile.cpp`: a `party` of one is valid when it names its bot as `camera` and has no `finder`, `instance`,
  `cleared` or `worldstate`: the camera alone, created on the client's game account, for a take that queues it.
- `BotStageMgr.cpp`: such a party makes the camera leave a group it is still in (the finder party of an earlier
  run). Not exercised by the runs above: the restage found the camera in no group.

Raw takes: `RAW-WINDOWS.md`.
