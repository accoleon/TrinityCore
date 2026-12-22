# Party run 11: the merged landing of slice/i1903jr (item 1903, Den of Nalorakk, map 2825, Mythic+)

Build 68e4036a4b93 (running revision read back). Six +20 (va-vf) and six +24 (wa-wf) keys, stage files `../../i1903ea/den-key{20,24}.stage`.

## Checks before the run (`merge-checks.txt`)

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903jr` | built and booted; `Missing name` 0, FATAL 0, ASSERT 0 |
| offline tests, new build directory `/tmp/jr-tests-2` in the builder | All tests passed (750025 assertions in 800 test cases) |
| rotation-dsl-tree, dslcheck-pool, dslcheck-siblings, dslview-kits (`SRC` = slice tree) | exit 0 each |
| `bot-state-teardown.py --ref slice/i1903jr` | 0 findings |
| `bot-event-log-schema.py --ref slice/i1903jr` | ok, 0 failing (schema v8 unchanged) |
| `wow-sql-migration check --stack i1903jr` | ok, 0 pending |
| `wow-sql-migration check --stack live` | ok; 31 world and 17 characters files pending on live; 7 drift warnings (files edited since live applied them) |
| `tidy gate --base e35382bde322 --tip 68e4036a4b93 --jobs 6` | 0 new, 73 existing, 0 suppressed; 136 of 137 translation units compared, `Player.cpp` timed out at the tip and was not compared (`tidy-gate.txt`) |

The six `Bot.Dungeon.*` keys (`KeystoneForces`, `ForcesLeaveOut`, `GatherMaxCreatures`, `OverlapPullYards`, `WalkOnLeftoverSeconds`, `GatherLearn`) were not in this slice's
`bots.conf` and were added with their comment blocks.
